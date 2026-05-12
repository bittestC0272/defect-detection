# C++ Core — Industrial Defect Detection

본 디렉토리는 양산 검사 SW에 직접 통합 가능한 **C++17 + OpenCV** 기반 코어입니다.
Python 측은 R&D / Deep Learning 전용이며, 실제 운용 SW는 이 C++ 코어가 담당합니다.

## 구성

| 파일 | 역할 |
|---|---|
| `include/classical_detector.hpp` / `src/classical_detector.cpp` | Threshold + Morphology + Blob 기반 결함 검출 |
| `include/dimension_measure.hpp` / `src/dimension_measure.cpp` | Sub-pixel edge fitting 기반 치수 측정 |
| `src/c_api.cpp` | C# P/Invoke용 C ABI export (defectvis.dll) |
| `app/main.cpp` | CLI 도구 (detect / measure / benchmark) |
| `CMakeLists.txt` | 빌드 스크립트 (static lib + shared dll + cli) |

## 빌드 (Windows + Visual Studio)

```powershell
# OpenCV가 C:\opencv\build 에 설치되어 있다고 가정
cd cpp
cmake -B build -S . -DOpenCV_DIR="C:/opencv/build"
cmake --build build --config Release
```

산출물:
- `build/Release/defectvis.dll`  ← C# WPF UI 가 P/Invoke 로 로드
- `build/Release/defect_cli.exe` ← 단독 CLI

## 사용 예

```powershell
# 결함 검출
.\build\Release\defect_cli.exe detect sample.png result.png

# 치수 측정 (mm/pixel = 0.01)
.\build\Release\defect_cli.exe measure sample.png 0.01

# 처리 속도 벤치마크 (100회 평균)
.\build\Release\defect_cli.exe benchmark sample.png 100
```

## MFC 이식 가이드

- `ClassicalDetector` / `DimensionMeasure` 는 OpenCV 의존만 가짐 → MFC 다이얼로그 클래스에서 직접 멤버로 보유 가능
- 이미지는 `CImage` ↔ `cv::Mat` 변환만 추가하면 됨
- 별도 thread (예: `std::async`) 에서 detect 후 UI thread로 결과 마샬링

## 산업 적용 시 추가 고려

- **Multi-threading**: 라인스캔 환경에선 buffer queue + thread pool 도입
- **GPU 가속**: cv::cuda 네임스페이스로 GaussianBlur / Sobel 이식
- **검사 영역(ROI)**: 외부에서 ROI rect 주입하는 오버로드 추가
- **Recipe 저장**: `Config` 구조체를 JSON 직렬화 (nlohmann/json 권장)
