package com.factorytwin.fakeserver;

import java.util.Map;
import org.springframework.http.ResponseEntity;
import org.springframework.web.bind.annotation.DeleteMapping;
import org.springframework.web.bind.annotation.ExceptionHandler;
import org.springframework.web.bind.annotation.GetMapping;
import org.springframework.web.bind.annotation.PathVariable;
import org.springframework.web.bind.annotation.PostMapping;
import org.springframework.web.bind.annotation.RequestMapping;
import org.springframework.web.bind.annotation.RequestParam;
import org.springframework.web.bind.annotation.RestController;

// 시험용 조작. 실제 Spring 서버에는 없는 길. 요청 예시는 requests.http 참고
//   POST   /fake/cut/P4            P4 alive 끊기 (6초 뒤 link 0)
//   DELETE /fake/cut/P4            다시 잇기
//   POST   /fake/force/P2?st=FAULT P2 상태 고정
//   DELETE /fake/force/P2          고정 풀기
//   POST   /fake/pause · /fake/resume
//   POST   /fake/slow?seconds=1.5  응답 늦추기 (0이면 정상)
//   POST   /fake/reset             처음 상태로
//   POST   /fake/fault?code=F02&at=P2[&test=1]   이상 발생 (실습 08)
//   POST   /fake/fault/1?stage=SEEN              단계 바꾸기 (RAISED · SEEN · CLEARED)
//   DELETE /fake/faults                          이상 목록 비우기
//   GET    /fake/status            지금 조작 상태
@RestController
@RequestMapping("/fake")
public class FakeControlController {

    private final FactoryScenario scenario;

    public FakeControlController(FactoryScenario scenario) {
        this.scenario = scenario;
    }

    @PostMapping("/cut/{id}")
    public Map<String, Object> cut(@PathVariable("id") String id) {
        scenario.setCut(id, true);
        return scenario.status();
    }

    @DeleteMapping("/cut/{id}")
    public Map<String, Object> uncut(@PathVariable("id") String id) {
        scenario.setCut(id, false);
        return scenario.status();
    }

    @PostMapping("/force/{id}")
    public Map<String, Object> force(@PathVariable("id") String id, @RequestParam("st") String st) {
        scenario.setForce(id, st);
        return scenario.status();
    }

    @DeleteMapping("/force/{id}")
    public Map<String, Object> unforce(@PathVariable("id") String id) {
        scenario.setForce(id, null);
        return scenario.status();
    }

    @PostMapping("/pause")
    public Map<String, Object> pause() {
        scenario.setPaused(true);
        return scenario.status();
    }

    @PostMapping("/resume")
    public Map<String, Object> resume() {
        scenario.setPaused(false);
        return scenario.status();
    }

    @PostMapping("/slow")
    public Map<String, Object> slow(@RequestParam("seconds") double seconds) {
        scenario.setSlowSeconds(seconds);
        return scenario.status();
    }

    @PostMapping("/reset")
    public Map<String, Object> reset() {
        scenario.reset();
        return scenario.status();
    }

    @PostMapping("/fault")
    public Map<String, Object> fault(@RequestParam("code") String code, @RequestParam("at") String at,
                                     @RequestParam(value = "test", defaultValue = "0") int test) {
        int seq = scenario.raiseFault(code, at, test != 0);
        Map<String, Object> m = scenario.status();
        m.put("raised_seq", seq);
        return m;
    }

    @PostMapping("/fault/{seq}")
    public Map<String, Object> faultStage(@PathVariable("seq") int seq, @RequestParam("stage") String stage) {
        scenario.setFaultStage(seq, stage);
        return scenario.status();
    }

    @DeleteMapping("/faults")
    public Map<String, Object> clearFaults() {
        scenario.clearFaults();
        return scenario.status();
    }

    @GetMapping("/status")
    public Map<String, Object> status() {
        return scenario.status();
    }

    @ExceptionHandler(IllegalArgumentException.class)
    public ResponseEntity<Map<String, String>> badRequest(IllegalArgumentException e) {
        return ResponseEntity.badRequest().body(Map.of("error", e.getMessage()));
    }
}
