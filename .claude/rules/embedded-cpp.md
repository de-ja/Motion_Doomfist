---
paths:
  - "firmware/**/*.{cpp,h,ino,ini}"
---

# Embedded C++ rules

- Keep callbacks and interrupt-adjacent code short, nonblocking, and free of
  serial printing. Move work into a queue or main-loop state machine.
- Avoid heap allocation and unbounded work in steady-state sample loops.
- Use fixed-width integer types for wire formats and hardware registers.
- Handle `millis()` and `micros()` rollover with unsigned subtraction.
- Check hardware/API return values when failure changes safety or data validity.
- Put tunable rates, pins, thresholds, and timeouts in named constants or
  configuration structs, with units in the name.
- Comment important function calls when parameters, thread context, ownership,
  or hardware side effects are not self-evident.
- Use Doxygen `///` comments on public classes, structs, constants, and function
  declarations. Document parameters with `@param` or `@param[in,out]`, return
  meaning with `@return`, and behavioral caveats with `@note` or `@warning`.
- Put reusable API documentation in headers so VS Code hover information is
  available to callers. In `.cpp` files, use `//` comments for implementation
  rationale and do not duplicate the header documentation.
- Document internal free functions and Arduino `setup()`/`loop()` with a brief
  `/// @brief` when their role is not already expressed by a public declaration.
- Never hide packet loss by silently rewriting received sequence numbers.
- Serial diagnostics must be rate-limited and must not run inside radio
  callbacks. Aggregate high-rate telemetry into human-readable status.
- Build all affected PlatformIO environments after edits. A successful build
  does not replace a hardware test.
