package com.factorytwin.fakeserver;

import org.springframework.boot.SpringApplication;
import org.springframework.boot.autoconfigure.SpringBootApplication;
import org.springframework.scheduling.annotation.EnableScheduling;

// 실습 06 가짜 Spring 서버.
// GET /state 를 Pi5 → Spring 실enario.tick()을 50ms마다 부르려고 붙임 (Initializr가 만든 파일에 이 줄만 더하면 됨)
@SpringBootApplication
        // @EnableScheduling: FactorySc
@EnableScheduling
public class FakeServerApplication {

    public static void main(String[] args) {
        SpringApplication.run(FakeServerApplication.class, args);
    }
}
