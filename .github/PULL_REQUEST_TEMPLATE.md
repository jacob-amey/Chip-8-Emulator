## Summary

Describe the behavior or maintenance problem this change addresses and the chosen solution.

## Verification

List the exact commands run and their outcomes. Include a screenshot for visible SDL or
BytePong changes and a ROM reproduction result for BytePong source changes.

## Checklist

- [ ] The change is focused and contains no unrelated generated files.
- [ ] New behavior is covered through a public interface or process boundary.
- [ ] Compatibility, timing, and error-handling decisions are documented where relevant.
- [ ] `scripts/check_format.sh --check` passes.
- [ ] `scripts/verify.sh` passes, or any unavailable check is explained above.
- [ ] BytePong source and `roms/bytepong.ch8` match byte for byte when either changed.
- [ ] User-facing behavior is reflected in the README, specification, or changelog.
