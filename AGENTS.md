# ActionCheckPrototype - Project Instructions

## Project Overview

This is a first-person melee combat prototype
built with Unreal Engine 5.8.4 and C++.

The main purpose is to validate a gesture-based
action recognition and skill execution system.

Read the full design specification:
Docs/ActionCheckPrototypeSpec.md

## Technical Requirements

1. Use Unreal Engine 5.8.4.
2. Use C++ for core gameplay logic.
3. Use Blueprint for visual setup and presentation
   when appropriate.
4. Do not introduce unnecessary third-party dependencies.
5. Keep all important gameplay parameters centralized.
6. Do not use weapon mesh collision to determine
   whether a skill is successfully activated.
7. Separate gesture recognition from skill execution.
8. Keep gesture recognition logic testable and
   independent of UI and world actors.

## Development Rules

1. Implement one milestone at a time.
2. Do not implement the entire game in one task.
3. Inspect existing code before modifying it.
4. Preserve the existing project structure.
5. Do not change the Unreal Engine version.
6. Build and test after each milestone.
7. Never claim a build or test succeeded unless
   it was actually executed successfully.
8. Explain modified files and implementation decisions.
9. Document assumptions and known limitations.

## Priority

Follow the P0-P4 implementation order in
ActionCheckPrototypeSpec.md.