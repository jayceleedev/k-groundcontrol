# app/util (바탕 0층)
역할: 여러 모듈이 함께 쓰는 작은 도우미 함수를 한 곳에 둬요.
수명: 없음(순수 함수).
받는 것: 파일 경로와 내용.
주는 것: Files.h의 writeWhole(다 쓰거나 하나도 안 씀, QSaveFile), ModuleId 24.
기여: 없음.
의존: app/errors, Qt Core.
안 하는 것: 폴더 자리는 app/paths가, 파일 형식은 그 형식의 주인 모듈이 맡아요.
