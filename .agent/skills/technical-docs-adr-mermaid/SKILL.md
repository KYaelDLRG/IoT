---
name: technical-docs-adr-mermaid
description: >-
  Engineering documentation standards in Markdown: Architecture Decision Records (ADRs),
  GitHub-compatible Mermaid hardware block diagrams and firmware flowcharts, BOM/viability
  tables, and rubric-aligned technical writing (4/4 Excelente).
---

# Technical Documentation, ADRs & Mermaid (`technical-docs-adr-mermaid`)

Use this skill when writing or reviewing `README.md`, `docs/adr/*.md`, `docs/metodologia.md`, `docs/viabilidad.md`, and `CHANGELOG.md`.

## 1. Architecture Decision Records (ADR) Format
Structure every ADR in `docs/adr/NNN-titulo-kebab-case.md` with:
1. **Estado, Fecha y Contexto Técnico:** Delimit physical, operational, and economic constraints.
2. **Alternativas Evaluadas:** Compare the selected embedded architecture against general-purpose PCs/servers and commercial off-the-shelf monitors using quantitative metrics (power in W/mA, cost in MXN, response latency in ms, galvanic isolation in Vrms).
3. **Decisión y Justificación Técnica:** Detail MCU peripherals (ISR, Hardware WDT, SRAM queue, TLS coprocessor) and electronic protection (`4N35`).
4. **Consecuencias y Mitigaciones:** Document trade-offs (32 KB SRAM limit, single-phase witness sensing) and how firmware/hardware design mitigates them.

## 2. Mermaid Diagram Rules (GitHub Flavored Markdown)
- Use only GitHub-supported diagram types (`flowchart TD`, `flowchart LR`, `sequenceDiagram`, `stateDiagram-v2`).
- **Always quote node labels** containing parentheses, slashes, `<`, `>`, Ω, or punctuation: `ISR["ISR en D2 (< 1 ms)"]`.
- Avoid raw HTML tags inside Mermaid node labels.

## 3. Rubric Alignment Checklist (5 x 20% = 100/100)
- **Quantitative Precision:** Every claim must cite verifiable metrics (`< 1 ms` ISR, `>= 99.5%` Uptime target, `100` offline events, `5000 Vrms` isolation, `5.5 s` WDT, BOM in `MXN`, current in `mA`, Flash/SRAM usage).
- **Traceability:** Cross-link hardware pins (`D2`–`D6`), firmware functions (`isrDetectarEnergia`, `procesarColaOffline`), and SQL objects (`telemetria_energia_edge`, `v_resumen_energia_diario`, `v_kpis_energia_24h`).
