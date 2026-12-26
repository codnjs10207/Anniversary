# Anniversary

언리얼 엔진 5.8 C++ 프로젝트.

1. Visual Studio에 「C++를 사용한 게임 개발」 워크로드를 설치한다.
2. `Anniversary.uproject`를 우클릭하고 **Generate Visual Studio project files**를 고른다.
3. 생긴 솔루션을 열어 `Development Editor` / `Win64`로 빌드한다.

| 위치 | 내용 |
| --- | --- |
| `Source/Anniversary/Public/Data/AnniversaryRows.h` | DataTable 행 구조체와 열거형 |
| `Source/Anniversary/Public/Progress/AnniversaryProgressSubsystem.h` | 진행 규칙. 화면은 이 클래스의 함수만 부른다 |
| `Data/*.csv` | DataTable에 가져올 내용. 파일 이름이 표 이름이다 |
| `Source/Anniversary/Public/Save/AnniversarySaveGame.h` | 세이브 클래스 |

DataTable 에셋은 에디터에서 **Miscellaneous > Data Table**로 만들고 행 구조체를 고른다. 만든 표는 **프로젝트 설정 > Game > Anniversary**에 지정한다.

진행 규칙의 자동 테스트는 **Tools > Session Frontend > Automation**의 `Anniversary.Progress`에 있다. `Data` 폴더의 CSV를 직접 읽으므로 DataTable 에셋이 없어도 돌아간다.
