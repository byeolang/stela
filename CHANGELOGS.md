# Changelog

All notable changes to this repository will be documented in this file.

## v0.1.8
stela now supports arrays, single line comments and saving to a file, and it
keeps comments and the order of children when a file is parsed and written
back. Versions gained a rev segment. Indentation and DEDENT handling, CRLF
input, out of range int literals and several writer outputs were fixed.

+ feat(stela): let parser handle single line of comment
+ refactor(stela): change the structure to reduce complexity
+ refactor(stela): improving code conciseness through restrictions
+ refactor(verStela): improve parsing version and concise it.
+ refactor(stela): remove rootStela class
+ feat(writer): keep comments across parse and write
+ feat(ast): keep children in the order they were added
+ feat(ast): add a rev segment and rename fix to patch
+ refactor(ast): make valStela an ADT over numStela and boolStela
+ refactor(writer): render arrays by traversal instead of a literal builder
+ feat(stela): support arrays
+ feat(visitor): stela now supports serialization to a file
- fix(stela): stelaWriter couldn't handle inline comment at array definition
- fix(stela): shouldn't return DEDENT token twice
- fix(stela): when parser mets newline token, it manipulates state instance according to the depth of indentation
- fix(parser): stop an out of range int literal from killing the process
- fix(parser): accept CRLF input
- fix(ast): sub(name) no longer inserts a blank child on a miss
- fix(parser): stop nchar* parse overloads recursing into themselves

## v0.1.7
- fix header include error. let them export headers as public

## v0.1.6
* migrates `indep` project to seperate one to reuse other projects

## v0.1.5
+ update latest patch for build-common (windows build compatibility)

## v0.1.4
- fixed build error on Windows with the latest MSVC toolchain.
- `builder.py` now supports `doc` and `pubdoc` commands for generating and publishing documentation.

## v0.1.3
- build error occurs when stela is called to FetchContent by host project
- host project can't call FetchContent to this because header files of stela aren't exposed to the public.

## v0.1.2
- dependency checking has been added by using build-common cmake function.

## v0.1.1
- fully working `stela` repository, with all features and functionality from the pre-split history.

## Pre-split history

Before this repository was created, stela-related development happened inside the main `byeol` repository.

That earlier history is not reproduced here in full.
Please refer to the `byeol` repository for detailed pre-split changelog entries, design context, and implementation history.

Selected milestones related to stela before the split:

- Introduced the configuration / manifest layer used by the byeol ecosystem.
- Expanded its role in pack and metadata handling.
- Established its direction as a distinct layer worth separating into its own repository.

## v0.1.0
+ Initial standalone `stela` repository.
+ Initial repository layout, build setup, and documentation.
