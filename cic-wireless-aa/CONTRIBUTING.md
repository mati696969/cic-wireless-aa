# Contributing

- Keep portable protocol/descriptor logic separate from QNX-specific backends.
- Do not add guessed Realtek register sequences, firmware names, undocumented Combox behavior, or unverified CIC patches.
- Include a host-side test for portable parsing/state logic.
- Clearly label synthetic fixtures and host tests; never describe them as hardware validation.
- Do not commit proprietary firmware, vendor archives, credentials, phone identifiers, vehicle VINs, or dumps containing personal data.
- Preserve upstream copyright and license notices when importing vendor code. Review the exact Edimax GPL archive and its license before copying any implementation.
- Hardware changes must include the exact CIC build, QNX component/version, adapter USB descriptors, and test procedure.
