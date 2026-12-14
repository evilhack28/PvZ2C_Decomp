# See README.md. Windows: `choco install make` (or `winget install ezwinports.make`),
# or run tools/*.py directly.

# On Windows run every recipe in Git's bash, so make behaves the same from PowerShell or cmd
ifeq ($(OS),Windows_NT)
  GITBASH := $(firstword $(wildcard C:/PROGRA~1/Git/bin/bash.exe))
  ifneq ($(GITBASH),)
    SHELL := $(GITBASH)
  endif
endif

PYTHON ?=$(shell python -c "" >/dev/null 2>&1 && echo python || echo "py -3")
# each analysis worker holds ~0.5 GB; past ~10 they only cost memory (28 jobs: 84 s, 11: 61 s)
JOBS   ?= $(shell n=$$(nproc 2>/dev/null || echo 4); [ $$n -gt 16 ] && n=16; echo $$n)
FUNC   ?=
PLANT  ?=

APK ?=

.PHONY: all setup extract configure report badges check progress diff first-diff plant flags scaffold format clean help

all: check                    ## compile everything and verify nothing regressed

setup:                        ## install Python deps, the NDK, and the reference lib
	./installDependencies.sh

extract:                      ## pull libSrc.so from the APK:  make extract APK=<path-or-url>
	@test -n "$(APK)" || { echo "usage: make extract APK=<3.5.7 apk>"; exit 2; }
	$(PYTHON) tools/setup.py extract $(APK)

configure:                    ## (re)detect the NDK and libSrc.so on this machine
	$(PYTHON) tools/setup.py configure

report:                       ## refresh the report.json progress baseline
	$(PYTHON) tools/progress.py --report report.json --jobs $(JOBS)
	$(PYTHON) tools/badges.py

badges:                       ## rewrite the README status box from report.json
	$(PYTHON) tools/badges.py

check:                        ## compile all of src/ and fail on any regression vs report.json
	$(PYTHON) tools/progress.py --cache --check report.json --jobs $(JOBS) --quiet

progress:                     ## full progress table (add `PLANT=Iceburg` to filter)
	$(PYTHON) tools/progress.py --jobs $(JOBS) $(PLANT)

diff:                         ## game-vs-ours listing:  make diff FUNC=<mangled>
	@test -n "$(FUNC)" || { echo "usage: make diff FUNC=<mangled symbol>"; exit 2; }
	$(PYTHON) tools/wd.py $(FUNC)

first-diff:                   ## largest not-yet-matching functions (PLANT= to filter)
	$(PYTHON) first_diff.py $(PLANT)

plant:                        ## one plant's methods:  make plant PLANT=Iceburg
	@test -n "$(PLANT)" || { echo "usage: make plant PLANT=<Name>"; exit 2; }
	$(PYTHON) tools/check.py plant $(PLANT) --todo

flags:                        ## the exact compiler flags for one file:  make flags FILE=src/.../X.cpp
	@test -n "$(FILE)" || { echo "usage: make flags FILE=<src/...cpp>"; exit 2; }
	@$(PYTHON) tools/config.py $(FILE)

scaffold:                     ## regenerate the src/ stubs + units.json
	$(PYTHON) tools/setup.py scaffold

format:                       ## clang-format every source file in place
	@command -v clang-format >/dev/null || { echo "clang-format not found"; exit 2; }
	find src -name '*.cpp' -o -name '*.h' | xargs clang-format -i

clean:                        ## remove build artifacts (report.json is kept)
	rm -rf build

help:
	@grep -hE '^[a-z-]+:.*?## ' $(MAKEFILE_LIST) | sort | \
	  awk 'BEGIN{FS=":.*?## "}{printf "  \033[36m%-12s\033[0m %s\n", $$1, $$2}'
