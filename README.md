---
vault: GROP
full_name: Great Repository Of my Project
created: 2026-10-09
owner: 김예성
---

# GROP

내가 해 온, 그리고 앞으로 할 프로젝트 활동을 한곳에 모으는 지식 보관소.
최종 목적은 포트폴리오 **생성** 및 여러 에이전트 간의 능동적 정보 교류이다

## 원칙

- **대화는 작업대, 볼트가 기억이다.** AI와의 대화는 원자료일 뿐이고, 남겨야 할 것만 여기로 옮긴다.
- **이곳의 내용을 진실이자 판단의 기준으로 삼는다.** 같은 내용을 Notion·대화·다른 곳에 원본으로 두지 않는다.
- **구조는 내용이 생길 때 만든다.** 빈 폴더와 템플릿을 미리 깔지 않는다.

## 구조

```
GROP/
├── README.md        ← 이 파일. 전체 목차
├── AGENTS.md        ← AI 에이전트가 이 볼트를 다루는 규칙
├── docs/
│   ├── decisions.md ← 볼트 자체에 대한 결정 기록
│   ├── ENTRY_SPEC.md ← 결정 항목의 공통 기록 기준
│   ├── NOTE_SPEC.md  ← 프로젝트 노트 기준과 템플릿
│   └── MIGRATION_PROMPT.md ← 프로젝트 이관 프롬프트와 이관 기록
├── projects/        ← 프로젝트별 폴더 (이주할 때 하나씩 생성)
│   └── <slug>/
│       ├── README.md     ← 지도: 개요·역할, 흐름, 쟁점 파일 목록
│       ├── decisions.md  ← 결정 원장 = 탐색토큰 색인 (항목마다 상세 링크)
│       └── <단계>/       ← 쟁점 파일. 쟁점 하나 = 파일 하나
└── private/         ← 비공개 영역. 별도 비공개 저장소, 공개 쪽 git에서 제외
```

규칙 문서: [AGENTS.md](AGENTS.md) · [docs/decisions.md](docs/decisions.md) · [ENTRY_SPEC](docs/ENTRY_SPEC.md) · [NOTE_SPEC](docs/NOTE_SPEC.md) · [SESSION_SPEC](docs/SESSION_SPEC.md) · [MIGRATION_PROMPT](docs/MIGRATION_PROMPT.md) · 비공개 영역 안내: [private/README.md](private/README.md)

## 프로젝트 목록

| 프로젝트 | 폴더 | 상태 |
|---|---|---|
| 로봇손 제작 프로젝트 | [projects/robot-hand](projects/robot-hand/README.md) | 진행중 |
| 한일공동수업 음향 부양 프로젝트 | [projects/acoustic-levitation](projects/acoustic-levitation/README.md) | 진행중 |
| 영어Ⅰ SDGs 포스터 수행평가 | [projects/sdgs-poster](projects/sdgs-poster/README.md) | 에세이 시험 대기 |

## 운영 규칙

- **대화 제목**: 기록 대상이면 `[프로젝트] 주제` 형식. 일회성 질문은 태그 없음.
- **세션 시작**: 첫 메시지에 "어떤 프로젝트, 오늘 목표" 한 줄.
- **세션 종료**: "정리" → 새 결정과 진행 상황을 해당 프로젝트 파일에 추가.
- **승격 기준**: 같은 주제로 두 번째 세션이거나 산출물이 나오면 Claude 프로젝트와 `projects/<slug>/`를 함께 만든다.
- **이름**: 같은 대상은 늘 같은 이름으로 부른다. 파일명과 결정 제목에 검색될 단어를 넣는다.
- **링크**: 공개↔비공개 양방향 링크 허용. 단, `private/` 파일명은 중립적으로 짓는다(사람 이름·평가·민감한 상황은 본문에만).
