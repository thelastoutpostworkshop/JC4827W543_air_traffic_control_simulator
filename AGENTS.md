# Air Traffic Control Simulator

- Read [PLAN.md](PLAN.md) for the development roadmap. Update the checkboxes when the corresponding checks pass.
- Keep the interface modern and full-colour. Use a contemporary aviation map, clear typography and purposeful motion. Avoid retro styling and CRT effects.
- Use Arduino Maker Workshop MCP for board discovery, builds, uploads and serial capture. Distinguish desktop test results from checks performed on the physical board.
- Use `atc-jc4827w543` for release builds and `atc-jc4827w543-dev` for developer benchmarks. Pass the intended profile explicitly to every Maker Workshop compile and upload. Verify its build properties before compiling. Only package the release profile.
- End every project response with **Suggested commit** followed by one short, imperative Git commit message in backticks. Describe the actual change, or the proposed next change for a planning-only response. Giving a message does not imply creating a commit.
