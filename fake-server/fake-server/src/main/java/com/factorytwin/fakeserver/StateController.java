package com.factorytwin.fakeserver;

import com.factorytwin.fakeserver.StateDtos.StateResponse;
import org.springframework.web.bind.annotation.GetMapping;
import org.springframework.web.bind.annotation.RestController;

// 언리얼 FactoryApiSubsystem이 0.5초마다 부르는 곳
@RestController
public class StateController {

    private final FactoryScenario scenario;

    public StateController(FactoryScenario scenario) {
        this.scenario = scenario;
    }

    @GetMapping("/state")
    public StateResponse state() throws InterruptedException {
        double slow = scenario.getSlowSeconds();
        if (slow > 0) {
            Thread.sleep((long) (slow * 1000)); // 늦은 서버 흉내 (언리얼 타임아웃 1초 시험)
        }
        return scenario.snapshot();
    }
}
