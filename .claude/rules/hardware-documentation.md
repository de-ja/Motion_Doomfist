---
paths:
  - "**/*.md"
  - "docs/**/*"
  - "vendor/**/*"
---

# Hardware and documentation rules

- Prefer vendor schematic and datasheet evidence over merchant descriptions or
  silkscreen assumptions. State whether a conclusion is measured, documented,
  or inferred.
- Include voltage level, common-ground requirement, direction, MCU GPIO name,
  and board silkscreen label in wiring documentation.
- Keep terminology exact: ESP32 GPIO numbers, STM32 port names such as PD9, and
  WeAct labels such as D9 are related but not interchangeable notations.
- Do not invent capabilities from a package marking. An MPU device reporting
  WHO_AM_I 0x70 with no readable AK8963 must be treated as 6-DoF unless new
  hardware evidence establishes otherwise.
- Update commands and relative links after moving a PlatformIO project.
- Document present behavior separately from planned behavior.
