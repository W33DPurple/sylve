`build.yml` goes in the public repository as `.github/workflows/build.yml`, at its root, beside `sylve/` and `appli_dep/`
(GitHub reads no other place). It runs only when started by hand: Actions > "Linux and macOS" > Run workflow, or
`gh workflow run build.yml`. It compiles, plays `app/tests/robot/14_accueil.txt` without a screen, and keeps the archives
30 days on the page of the run. It publishes nothing.

Machines and versions checked in GitHub's documentation in December 2026: `ubuntu-24.04` with the image `ubuntu:22.04`,
`macos-15` (Apple Silicon), `macos-15-intel` (until November 2027; then `macos-26-intel`).
