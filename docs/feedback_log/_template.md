# YYYY-MM-DD — Day NN — {제목}

> Tag: `optics` / `algorithm` / `evaluation` / `failure-analysis`

## 1. Hypothesis

이번 반복에서 검증하려는 가설을 1~2 문장으로.
(예: "백라이트 조명이 알루미늄 호일의 핀홀 검출에 측면 조명보다 우위일 것")

## 2. Setup

| 항목 | 값 |
|---|---|
| 데이터 | 알루미늄 호일 15×15 cm, 결함 5종 30장 |
| 카메라 | (모델·해상도·작동거리) |
| 렌즈 | (초점거리·조리개) |
| 조명 | (종류·위치·색온도) |
| 파라미터 | (Threshold, blur σ 등 변경한 값만) |
| Hash / Commit | `git rev-parse --short HEAD` |

## 3. Observation

### 정량
- (지표 1): 값
- (지표 2): 값
- 처리시간: __ ms/frame

### 정성
- (사진 첨부 — `images/YYYY-MM-DD_*.png`)
- 잘 검출된 케이스: ...
- 놓친 케이스: ...
- 과검(false positive): ...

## 4. Feedback

결과로부터 얻은 시그널. 무엇이 부족한가, 무엇이 의외였는가.

- ...
- ...

## 5. Decision

다음 반복으로 가져갈 변경.

- [ ] 변경 1
- [ ] 변경 2

## 6. AI Assist Note (해당 시)

- Claude/Copilot 등으로 생성한 부분: ...
- 직접 검증·수정한 부분: ...
- 받아들이지 않은 제안과 그 이유: ...
