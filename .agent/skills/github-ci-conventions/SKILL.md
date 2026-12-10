---
name: github-ci-conventions
description: >-
  GitHub engineering hygiene for embedded IoT repositories: Conventional Commits,
  secret scanning before commits, .gitignore protection for secrets.h, and GitHub Actions
  CI workflows compiling Arduino sketches with arduino-cli.
---

# GitHub Best Practices, Conventional Commits & CI/CD (`github-ci-conventions`)

Use this skill when structuring repository files, configuring `.github/workflows/`, updating `.gitignore`, auditing secrets, or preparing commit messages and `CHANGELOG.md` entries.

## 1. Conventional Commits Specification
Format all commits and version history entries as:
`<type>(<scope>): <imperative description in lowercase>`

- **Allowed types:** `feat`, `fix`, `docs`, `refactor`, `perf`, `test`, `ci`, `chore`.
- **Project scopes:** `firmware`, `hardware`, `cloud`, `dashboard`, `adr`, `docs`, `ci`.
- **Examples:**
  - `feat(firmware): implementar cola circular offline de 100 eventos en sram`
  - `fix(hardware): incorporar red de descarga rapida 220 ohm + led en riel 5v`
  - `feat(cloud): programar vigilancia offline con pg_cron y alertas telegram`
  - `ci(arduino): agregar workflow de compilacion para arduino uno r4 wifi`

## 2. Secret Protection & Pre-Delivery Audit
- Ensure `secrets.h`, `.env*`, build binaries (`*.bin`, `*.elf`, `*.hex`), and OS temporary files are listed in `.gitignore`.
- Distribute `secrets.example.h` with non-functional placeholders (`TU_WIFI_SSID`, `TU_SUPABASE_ANON_KEY`, `TU_BOT_TOKEN`, `TU_CHAT_ID`).
- Run a workspace-wide regex scan before completing any phase to verify zero leaked JWTs (`eyJ[A-Za-z0-9_-]+`), Telegram bot tokens (`[0-9]{8,10}:[A-Za-z0-9_-]{35}`), or real Wi-Fi credentials.

## 3. Continuous Integration (`arduino-ci.yml`)
- Trigger on `push` and `pull_request` affecting `firmware/**` or `.github/workflows/**`.
- Install `arduino-cli`, install core `arduino:renesas_uno`, copy `secrets.example.h` to `secrets.h` during CI build, and compile with `--fqbn arduino:renesas_uno:unor4wifi --warnings default`.
