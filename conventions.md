
# Pulp Game Convention Guide

> [!NOTE]
> This document defines the project’s naming and formatting conventions. It also defines rules to keep new modules consistent.

## Naming Conventions

- Spelling: The main spelling is united kingdom english.
- Variables: variables use snake_case.
- Functions: functions use snake_case.
- Constants: constants use UPPER_SNAKE.
- Structs: structs use PascalCase, and snake_case for their fields.
- Enums: Enums use snake_case with '_t' appended.
- Enumerators: Enumerators are prefixed with a capitalised two letter
prefix. preferably from their name(layer_t has LR_ and state_t has ST_)
and their names are in UPPER_SNAKE
- Files: files have a single descriptive word for their names e.g tile is the tile engine.

## Module organisation

modules are organised into .h public declarations files and a .c implementation file.
implementation files with internal types and structs have them defined in the .c file.

## Formatting

- Use K&R braces.
- Use two spaces for indentation; do not use tabs.
- Put one space between control keywords and parentheses.
- Put spaces around binary operators and assignments.
- Do not add a space between a function name and its parameter list.
- Place one declaration per line.
- Use trailing commas where supported and maintain declaration alignment.
- Keep comments concise and place them on their own line unless they explain a nearby expression.
- Maximum line length shall be 70 columns.
- Include local project headers before third-party headers.
- Standard header guards with `#ifndef`, `#define`, and `#endif`.
- Separate headers and implementation declarations with blank lines.
