package com.factorytwin.fakeserver;

import java.util.List;

// /state 응답 모양. 개발 계획서 05장 초안 + AGV mv·to.
// JSON 이름을 그대로 쓰려고 record 필드를 snake_case로 둠 (Jackson이 필드 이름 그대로 내보냄).
// null인 값은 JSON에 null로 나감 → 언리얼은 '모름'으로 처리 (v0.2: 0으로 채우지 않음)
public final class StateDtos {

    private StateDtos() {
    }

    public record StateResponse(
            int run_id,
            String run_kind,
            List<StationDto> stations,
            AgvDto agv,
            List<BodyDto> bodies,
            List<Object> faults,
            List<Object> devices) {
    }

    public record StationDto(
            String id,
            String st,          // IDLE / WAIT / WORK / DONE / FAULT
            String lamp,        // 0 / Yb / G / R / Rb
            String job,         // null이면 작업 없음
            String body,
            double st_age_s,    // 그 상태가 된 지 몇 초
            int link,           // 1 = 살아 있음, 0 = 끊김 (Pi5 판정 흉내)
            double last_age_s) { // 그 공정에서 마지막으로 받은 지 몇 초
    }

    public record AgvDto(
            String id,
            String seen,        // MOVING / WORKING_AT
            int mv,             // 1 = 이동 중, 0 = 정지
            String at,          // 서 있는 곳 (이동 중이면 떠난 곳)
            String to,          // 가는 곳 (정지 중이면 다음 곳)
            int link) {
    }

    public record BodyDto(
            String id,
            String state,
            String last_done,
            String result) {
    }
}
