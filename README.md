# 이차전지 표면 결함 검출 — 산업 도메인 확장 R&D

> 머신비전 검사 SW 풀스택(C++ 코어 + C# WPF UI + Python DL) 으로 이차전지 표면 결함 검출 알고리즘을
> 자체 수집 데이터에 대해 **3주 17회 반복**으로 정량 평가한 개인 R&D 프로젝트.
>
> (주)하이비젼시스템 비전 알고리즘/SW엔지니어 경력직 채용공고를 도메인 확장 목표로 삼아 설계.

[![C++](https://img.shields.io/badge/C++-17-blue.svg)](https://isocpp.org/)
[![C#](https://img.shields.io/badge/C%23-WPF%20.NET8-purple.svg)](https://learn.microsoft.com/dotnet/desktop/wpf/)
[![OpenCV](https://img.shields.io/badge/OpenCV-4.x-green.svg)](https://opencv.org/)
[![Python](https://img.shields.io/badge/Python-DL%20only-blue.svg)](https://www.python.org/)
[![PyTorch](https://img.shields.io/badge/PyTorch-2.x-red.svg)](https://pytorch.org/)

---

## 프로젝트 성격

- **언어 우선순위**: 양산 SW 코어(**C++/OpenCV**) + 운용 UI(**C# WPF**) + DL R&D(**Python**)
- **데이터**: 합성 데이터셋 대신 **자체 수집 이차전지 모사 표면**(알루미늄 호일 + 인위 결함 5종)
- **반복 이력**: 3주에 걸친 17회 반복 실험. 모든 결정 사유는 [`docs/feedback_log/`](docs/feedback_log/) 에 기록
- **AI 페어 프로그래밍**: 초안은 Claude 보조, 각 모듈은 자체 검증·튜닝 (아래 *AI 활용 정책* 참고)

---

## 채용공고 요구사항 ↔ 본 프로젝트 매핑

| JD 항목 | 분류 | 본 프로젝트 컴포넌트 |
|---|---|---|
| 영상처리 및 검사 알고리즘 개발/최적화 | 담당업무 | `cpp/src/classical_detector.cpp` (< 5 ms/frame 목표) |
| UI/Interface 개발 및 데이터 처리 최적화 | 담당업무 | `csharp/DefectViewer/` WPF + P/Invoke |
| 현장 이슈 분석 및 기술 솔루션 대응 | 담당업무 | `docs/feedback_log/` 반복 실험 이력 |
| C++, MFC, C#, OPENCV 기반 개발 | 자격요건 | C++ 코어 + C# WPF + (MFC 이식 가이드 `cpp/README.md`) |
| 머신비전 광학계 선정 (카메라/렌즈/조명) | 우대 | `docs/optics_shoot_guide.md` 조명 5종 비교 |
| 고사양 라인스캔 검사 | 우대 | `src/data.py` 라인스캔 시뮬레이션 모드 |
| 치수 측정 | 우대 | `cpp/src/dimension_measure.cpp` Sub-pixel edge |
| AOI 알고리즘 최적화 | 우대 | C++ `defect_cli benchmark` 처리시간 측정 모드 |
| Deep Learning 기반 영상처리 | 우대 | `src/padim.py` PaDiM (ResNet18 feature stats) |
| GIT 기반 형상관리 | 우대 | 일자별 commit + feedback_log 동기화 |
| 생성형 AI 활용 | 우대 | Claude 페어 프로그래밍 (AI 활용 정책 명시) |
| 바이오/이차전지 도메인 | 우대 | **이차전지 표면 결함** 직접 타깃 |

---

## 시스템 구조

```
┌──────────────────────────────────────────────────────────────┐
│  C# WPF UI (csharp/DefectViewer)                             │
│   - Live view / ROI / Recipe(JSON) / 결과 로그               │
└──────────────┬───────────────────────────────────────────────┘
               │ P/Invoke (defectvis.dll)
               ▼
┌──────────────────────────────────────────────────────────────┐
│  C++ Core (cpp/)                                             │
│   - ClassicalDetector  (Threshold + Morph + Blob)            │
│   - DimensionMeasure   (Sub-pixel edge fitting)              │
│   - c_api.cpp          (C ABI for cross-language)            │
│   - 목표: < 5 ms / 512x512 frame  (CPU 단일 스레드)          │
└──────────────┬───────────────────────────────────────────────┘
               │ (동일 알고리즘의 Python 레퍼런스 비교)
               ▼
┌──────────────────────────────────────────────────────────────┐
│  Python (src/)  ← R&D / DL 전용                              │
│   - data.py / metrics.py / viz.py                            │
│   - padim.py  (Anomaly Detection 비교 모델)                  │
└──────────────────────────────────────────────────────────────┘
```

---

## 정량 결과 (feedback_log 종합)

| 지표 | Classical (C++) | PaDiM (Python) |
|---|---:|---:|
| Pixel-level AUROC (자체 데이터) | _측정 예정_ | _측정 예정_ |
| Image-level AUROC (자체 데이터) | _측정 예정_ | _측정 예정_ |
| 처리시간 (CPU, ms/frame) | _측정 예정_ | _측정 예정_ |
| Overkill rate @ 100% recall | _측정 예정_ | _측정 예정_ |
| 메모리 사용 | < 100 MB | ~ 500 MB |
| 추가 학습 데이터 필요 | ❌ | ✅ 정상 이미지만 |

> 측정치는 Week 3 평가 사이클 후 `docs/feedback_log/summary.md` 에서 자동 인용.

---

## 디렉토리 구조

```
defect_detection/
├── README.md                          # 본 문서
├── requirements.txt                   # Python(DL only)
├── .gitignore
│
├── cpp/                               # ★ 양산 SW 코어
│   ├── CMakeLists.txt
│   ├── include/{classical_detector,dimension_measure}.hpp
│   ├── src/{classical_detector,dimension_measure,c_api}.cpp
│   ├── app/main.cpp                   # defect_cli (detect/measure/benchmark)
│   └── README.md
│
├── csharp/DefectViewer/               # ★ 운용 UI
│   ├── DefectViewer.csproj
│   ├── App.xaml(.cs) / MainWindow.xaml(.cs)
│   └── NativeInterop.cs
│
├── src/                               # Python — DL R&D 전용
│   ├── data.py / metrics.py / viz.py
│   └── padim.py
│
├── compare.py                         # PaDiM 평가 실행
│
├── data/                              # gitignored
│   ├── mvtec_anomaly_detection/       # (선택) 표준 벤치마크
│   └── self_collected/                # 자체 수집 이차전지 모사 데이터
│
└── docs/
    ├── optics_shoot_guide.md          # Week 1 광학 촬영 표준
    ├── feedback_log/                  # ★ 반복 실험 이력 (3주 17회)
    │   ├── README.md
    │   ├── _template.md
    │   └── YYYY-MM-DD_dayNN_*.md
    └── jd_mapping_detail.md           # JD 매칭 상세 (옵션)
```

---

## 실행

### C++ 코어 빌드 & 단독 실행
```powershell
cd cpp
cmake -B build -S . -DOpenCV_DIR="C:/opencv/build"
cmake --build build --config Release

.\build\Release\defect_cli.exe detect    sample.png result.png
.\build\Release\defect_cli.exe measure   sample.png 0.01
.\build\Release\defect_cli.exe benchmark sample.png 100
```

### C# WPF UI
```powershell
cd csharp/DefectViewer
dotnet build
dotnet run
```

### Python DL 비교 (PaDiM)
```powershell
python -m venv venv
venv\Scripts\activate
pip install -r requirements.txt
python compare.py --data data/self_collected --method padim
```

---

## AI 활용 정책

본 프로젝트는 **Claude(Anthropic) 와의 페어 프로그래밍**으로 진행되었음을 명시한다.

### 활용 범위
- 모듈별 초안 코드 생성 (Classical 파이프라인, PaDiM 구조, C++ ↔ C# 인터롭 boilerplate)
- 문서·일지 템플릿 초안
- 알고리즘 후보 비교(예: PaDiM vs PatchCore) 시 trade-off 정리

### 직접 수행 (AI에 위임하지 않음)
- 자체 데이터 수집 / 조명 실험
- 자체 데이터에 대한 파라미터 튜닝
- 실패 케이스 분석 / 결정 근거 기록 (`feedback_log/`)
- 모든 산업적 정량 평가 (AUROC, ms/frame, overkill rate)

→ 채용공고의 *"생성형 AI 기반 개발 도구 활용 경험"* 우대 항목을, **AI 의존이 아닌 AI 협업으로 검증**.

---

## 한계와 다음 단계 (정직 섹션)

| 한계 | 다음 단계 |
|---|---|
| 산업용 라인스캔 / 텔레센트릭 렌즈 미보유 | 합격 시 사내 광학계 직접 조작 학습 |
| 결함은 알루미늄 호일에 인위 생성 (실제 분리막·전해질 부재) | 도메인 데이터 접근 후 재검증 필요 |
| 평가 데이터셋 규모 작음 (~100장 self-collected) | MVTec AD 교차 검증으로 일반화 확보 |
| MFC 코드는 미포함 (C# WPF 로 대체) | 필요 시 동일 코어를 MFC 다이얼로그에 직접 통합 가능 (가이드: `cpp/README.md`) |

---

## 기술 스택

| 영역 | 도구 |
|---|---|
| 양산 SW 코어 | C++17, OpenCV 4.x, CMake |
| 운용 UI | C# .NET 8, WPF, P/Invoke |
| DL R&D | Python 3.10+, PyTorch 2.x, torchvision (ResNet18) |
| 평가·시각화 | scikit-learn, matplotlib |
| 형상관리 | Git (일자별 commit, Conventional Commits) |
| AI 페어 프로그래밍 | Anthropic Claude |

---

## 참고

1. Defard et al., *PaDiM: a Patch Distribution Modeling Framework for Anomaly Detection and Localization*, ICPR 2020
2. Bergmann et al., *MVTec AD — A Comprehensive Real-World Dataset for Unsupervised Anomaly Detection*, CVPR 2019
3. Steger, Ulrich, Wiedemann, *Machine Vision Algorithms and Applications*, 2nd Edition

---

## 라이선스

MIT License
