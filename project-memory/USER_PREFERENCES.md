# User preferences and permanent rules

These rules come from the project owner. They are permanent unless the owner changes them.

## Communication

- Always talk to the user in **Turkish**. Source code, identifiers and technical documentation may be English.
- Report real results only.
  - Separate verified facts from inferences.
  - Separate completed tests from pending ones.
  - Never report a task as 100 % complete while acceptance criteria are open.
- Explain what the user has to do step by step, in simple Turkish.

## Platform and delivery

- Target **Windows x64** only. Keep the native recompilation architecture (N64Recomp, N64ModernRuntime, RT64).
  - The game and the importer must not need an emulator.
  - Avoid unnecessary Linux game builds.
- The user's computer gets **no development tools**: no Git, Python, Visual Studio, CMake, Node.js or similar.
- Normal use needs no terminal command and no BAT file.
- Deliver double-clickable EXEs in **portable ZIP** packages, built by **GitHub Actions**.
- Avoid unnecessary repeated builds. Use the Claude Code usage budget efficiently.

## Data protection (never violate)

- Do not break working features. Keep all previous importer adapters working.
- Preserve:
  - saves;
  - wrestler folders and arena folders;
  - custom entrance music and videos;
  - Story Mode files;
  - settings and control layouts.
- Never overwrite user-modified JSON files automatically. Never overwrite the original roster or CAW slots.
- Never delete content without the user's approval.
- Duplicates: the default is to keep the existing item and skip it.
  - Update or replace only with explicit approval, a change summary and a backup.
- Scanning a ROM never imports. Placing a ROM in `roms/` never starts a bulk import. Content the user did not select is never registered.

## Honesty

- Never present unverified technical results as facts.
- Never report placeholder models or movesets as a successful import.
  - Never copy another wrestler's model or moveset to fake success.
- A name plus portrait is not a full wrestler import. Textures alone are not a full arena import.
- A compile is not an in-game test. Static analysis is not gameplay verification.

## Repository and security

- Do not merge into `main` without the user's approval. Do not rewrite branch history.
- Never write secrets, tokens or credentials into prompts, code or logs.
- The repository is public. It must contain no:
  - personal data;
  - unauthorized ROMs;
  - extracted game assets.
  Public CI artifacts and release ZIPs must not contain them either.
- Respect existing open-source and third-party licence obligations.
- Out of scope unless asked:
  - the separate Ultimate-VPW-Deluxe repository;
  - NMU Cutscene Lab code and branches.

## Product direction

- Extend the existing `Ultimate No Mercy Importer.exe`. Do not rewrite or rename it.
  - Long term it should become a general AKI Content Importer.
- Reuse existing code. Do not create parallel importer engines or roster systems.
