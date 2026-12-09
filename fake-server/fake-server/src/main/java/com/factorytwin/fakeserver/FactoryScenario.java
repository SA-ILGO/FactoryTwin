package com.factorytwin.fakeserver;

import com.factorytwin.fakeserver.StateDtos.AgvDto;
import com.factorytwin.fakeserver.StateDtos.BodyDto;
import com.factorytwin.fakeserver.StateDtos.FaultDto;
import com.factorytwin.fakeserver.StateDtos.StateResponse;
import com.factorytwin.fakeserver.StateDtos.StationDto;
import java.util.ArrayList;
import java.util.HashSet;
import java.util.LinkedHashMap;
import java.util.List;
import java.util.Map;
import java.util.Set;
import org.springframework.scheduling.annotation.Scheduled;
import org.springframework.stereotype.Component;

// 언리얼 MockFactoryFeed와 같은 시나리오.
// AGV가 LOAD → P1 → P2 → P3 → P4 → INSP 를 돌고, 서는 곳마다 WAIT 1초 → WORK 5초(LOAD 2초) → DONE 1초 → IDLE.
// 시험용 조작(cut · force · pause · slow)은 FakeControlController가 이 객체의 메서드를 부른다.
@Component
public class FactoryScenario {

    static final List<String> STATIONS = List.of("LOAD", "P1", "P2", "P3", "P4", "INSP");
    static final String AGV_ID = "AGV-001";

    static final double WORK_S = 5.0;
    static final double LOAD_S = 2.0;
    static final double TRAVEL_S = 4.0;
    static final double ALIVE_S = 2.0;       // 공정 ESP32 alive 주기 (v0.2)
    static final double LINK_LOST_S = 6.0;   // Pi5가 link 0으로 보는 때 (흉내: alive 3번 놓침)

    private static final Map<String, String> LAMP_FOR_ST = Map.of(
            "IDLE", "0", "WAIT", "Yb", "WORK", "G", "DONE", "G", "FAULT", "Rb");

    // 공정 하나의 지금 값
    private static final class Station {
        String st = "IDLE";
        String job;
        String body;
        double since;    // 이 상태가 된 시각 (초)
        double lastRx;   // 마지막 alive 시각 (초)
    }

    // 실습 08: 차체 이력과 이상
    static final int BODY_HISTORY = 6;       // /state bodies에 최근 몇 대까지 넣을지
    static final int NG_EVERY = 3;           // 3대마다 한 대 NG (검사 칸·차체 목록 확인용)

    private static final class Body {
        final String id;
        String state = "RUN";
        String lastDone;
        String result;

        Body(String id) {
            this.id = id;
        }
    }

    private static final class Fault {
        final int seq;
        final String code;
        final String at;
        final String body;
        String stage = "RAISED";
        final int test;

        Fault(int seq, String code, String at, String body, int test) {
            this.seq = seq;
            this.code = code;
            this.at = at;
            this.body = body;
            this.test = test;
        }
    }

    private final List<Body> bodies = new ArrayList<>();
    private final List<Fault> faults = new ArrayList<>();
    private int faultSeq = 0;

    private final Map<String, Station> stations = new LinkedHashMap<>();
    private int bodyNo = 1;
    private int stopIndex = 0;
    private boolean moving = false;
    private int phase = 0;
    private double nextStep;
    private double nextAlive;

    // 시험용 조작
    private final Set<String> cut = new HashSet<>();
    private final Map<String, String> forced = new LinkedHashMap<>();
    private final Map<String, Double> forcedSince = new LinkedHashMap<>();
    private boolean paused = false;
    private double slowSeconds = 0.0;

    public FactoryScenario() {
        reset();
    }

    private static double now() {
        return System.nanoTime() / 1_000_000_000.0;
    }

    private static double round2(double value) {
        return Math.round(value * 100.0) / 100.0;
    }

    // ---------------- 시나리오 ----------------

    public synchronized void reset() {
        double now = now();
        stations.clear();
        for (String id : STATIONS) {
            Station s = new Station();
            s.since = now;
            s.lastRx = now;
            stations.put(id, s);
        }
        bodyNo = 1;
        bodies.clear();
        bodies.add(new Body(body()));   // 처음 차체는 LOAD에 서 있는 AGV 위
        faults.clear();
        faultSeq = 0;
        stopIndex = 0;
        moving = false;
        phase = 0;
        nextStep = now + 1.0;
        nextAlive = now;
        cut.clear();
        forced.clear();
        forcedSince.clear();
        paused = false;
        slowSeconds = 0.0;
    }

    private String body() {
        return String.format("BODY-%03d", bodyNo);
    }

    private String job() {
        return String.format("JOB-%03d", bodyNo);
    }

    private void setSt(String id, String st, boolean withBody, double now) {
        Station s = stations.get(id);
        if (!s.st.equals(st)) {
            s.since = now;
        }
        s.st = st;
        s.body = withBody ? body() : null;
        s.job = withBody ? job() : null;
    }

    private void step(double now) {
        String id = STATIONS.get(stopIndex);
        boolean atLoad = stopIndex == 0;
        double wait;
        switch (phase) {
            case 0 -> { setSt(id, "WAIT", true, now); phase = 1; wait = 1.0; }            // 도착: 허가 대기
            case 1 -> { setSt(id, "WORK", true, now); phase = 2; wait = atLoad ? LOAD_S : WORK_S; }
            case 2 -> { setSt(id, "DONE", true, now); finishBody(id); phase = 3; wait = 1.0; } // 완료
            case 3 -> {                                                                    // 출발
                setSt(id, "IDLE", false, now);
                stopIndex = (stopIndex + 1) % STATIONS.size();
                moving = true;
                phase = 4;
                wait = TRAVEL_S;
            }
            default -> {                                                                   // 다음 정지 지점에 섬
                moving = false;
                if (stopIndex == 0) {
                    bodyNo++;
                    addBody();                                                             // 새 차체를 싣는다
                }
                phase = 0;
                wait = 0.3;
            }
        }
        nextStep = now + wait;
    }

    // 실습 08: 공정이 끝나면 지금 차체의 last_done을 고치고, 검사가 끝나면 결과를 붙인다
    private void finishBody(String stationId) {
        Body current = currentBody();
        if (current == null) {
            return;
        }
        current.lastDone = stationId;
        if ("INSP".equals(stationId)) {
            current.result = (bodyNo % NG_EVERY == 0) ? "NG" : "OK";
            current.state = "DONE";   // 검사까지 끝난 차체는 AGV에서 내린 것으로 봄 → 다음 LOAD까지 실린 차체 없음
        }
    }

    private Body currentBody() {
        String id = body();
        for (Body b : bodies) {
            if (b.id.equals(id)) {
                return b;
            }
        }
        return null;
    }

    private void addBody() {
        bodies.add(new Body(body()));
        while (bodies.size() > BODY_HISTORY) {
            bodies.remove(0);   // 오래된 것부터 (언리얼은 목록에서 빠진 차체를 지운다)
        }
    }

    // 50ms마다. 시나리오를 한 걸음 진행하고, 끊기지 않은 공정의 alive를 갱신
    @Scheduled(fixedRate = 50)
    public synchronized void tick() {
        double now = now();
        if (!paused && now >= nextStep) {
            step(now);
        }
        if (now >= nextAlive) {
            for (Map.Entry<String, Station> e : stations.entrySet()) {
                if (!cut.contains(e.getKey())) {
                    e.getValue().lastRx = now;
                }
            }
            nextAlive = now + ALIVE_S;
        }
    }

    // ---------------- /state ----------------

    public synchronized StateResponse snapshot() {
        double now = now();
        List<StationDto> list = new ArrayList<>();
        for (String id : STATIONS) {
            Station s = stations.get(id);
            String st = forced.getOrDefault(id, s.st);
            double since = forced.containsKey(id) ? forcedSince.get(id) : s.since;
            double lastAge = now - s.lastRx;
            list.add(new StationDto(
                    id, st, LAMP_FOR_ST.getOrDefault(st, "0"), s.job, s.body,
                    round2(now - since),
                    lastAge >= LINK_LOST_S ? 0 : 1,
                    round2(lastAge)));
        }

        String here = STATIONS.get(stopIndex);
        AgvDto agv;
        if (moving) {
            String prev = STATIONS.get((stopIndex - 1 + STATIONS.size()) % STATIONS.size());
            agv = new AgvDto(AGV_ID, "MOVING", 1, prev, here, 1);
        } else {
            String next = STATIONS.get((stopIndex + 1) % STATIONS.size());
            agv = new AgvDto(AGV_ID, "WORKING_AT", 0, here, next, 1);
        }

        List<BodyDto> bodyList = new ArrayList<>();
        for (Body b : bodies) {
            bodyList.add(new BodyDto(b.id, b.state, b.lastDone, b.result));
        }
        List<FaultDto> faultList = new ArrayList<>();
        for (Fault f : faults) {
            faultList.add(new FaultDto(f.seq, f.code, f.at, f.body, f.stage, f.test));
        }

        return new StateResponse(1, "FAKE", list, agv, bodyList, faultList, List.of());
    }

    // ---------------- 시험용 조작 ----------------

    private static String checkId(String id) {
        String upper = id.toUpperCase();
        if (!STATIONS.contains(upper)) {
            throw new IllegalArgumentException("모르는 공정: " + id + " (LOAD, P1~P4, INSP)");
        }
        return upper;
    }

    public synchronized void setCut(String id, boolean on) {
        String key = checkId(id);
        if (on) {
            cut.add(key);
        } else {
            cut.remove(key);
        }
    }

    public synchronized void setForce(String id, String st) {
        String key = checkId(id);
        if (st == null) {
            forced.remove(key);
            forcedSince.remove(key);
            return;
        }
        String upper = st.toUpperCase();
        if (!LAMP_FOR_ST.containsKey(upper)) {
            throw new IllegalArgumentException("모르는 st: " + st + " (IDLE, WAIT, WORK, DONE, FAULT)");
        }
        if (!upper.equals(forced.get(key))) {
            forcedSince.put(key, now()); // 같은 값으로 다시 고정하면 시각을 그대로 둠 → 언리얼 '건너뜀' 확인용
        }
        forced.put(key, upper);
    }

    // 실습 08: 이상 흉내. at이 공정이면 그 공정의 지금 차체를 붙인다
    public synchronized int raiseFault(String code, String at, boolean test) {
        String where = at.toUpperCase();
        String bodyAt = null;
        Station s = stations.get(where);
        if (s != null) {
            bodyAt = s.body;
        } else if (!where.equals(AGV_ID)) {
            throw new IllegalArgumentException("모르는 대상: " + at + " (LOAD, P1~P4, INSP, AGV-001)");
        }
        Fault f = new Fault(++faultSeq, code.toUpperCase(), where, bodyAt, test ? 1 : 0);
        faults.add(f);
        return f.seq;
    }

    public synchronized void setFaultStage(int seq, String stage) {
        String upper = stage.toUpperCase();
        if (!List.of("RAISED", "SEEN", "CLEARED").contains(upper)) {
            throw new IllegalArgumentException("모르는 stage: " + stage + " (RAISED, SEEN, CLEARED)");
        }
        for (Fault f : faults) {
            if (f.seq == seq) {
                f.stage = upper;
                return;
            }
        }
        throw new IllegalArgumentException("없는 이상 seq: " + seq);
    }

    public synchronized void clearFaults() {
        faults.clear();
    }

    public synchronized void setPaused(boolean on) {
        paused = on;
    }

    public synchronized void setSlowSeconds(double seconds) {
        slowSeconds = Math.max(0.0, seconds);
    }

    public synchronized double getSlowSeconds() {
        return slowSeconds;
    }

    public synchronized Map<String, Object> status() {
        Map<String, Object> m = new LinkedHashMap<>();
        m.put("cut", new ArrayList<>(cut));
        m.put("force", new LinkedHashMap<>(forced));
        m.put("paused", paused);
        m.put("slow_s", slowSeconds);
        m.put("agv_at", STATIONS.get(stopIndex));
        m.put("moving", moving);
        m.put("bodies", bodies.size());
        m.put("faults", faults.size());
        return m;
    }
}
