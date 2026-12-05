# Each plugin's Makefile sets ARTIFACT (the release name its CI passes) and includes this.
# make            setup, build, release
# make setup      the submodules shallow at their pinned commits, plus Metamod:Source's hl2sdk-manifests and khook
# make build      Linux in docker if it runs, else natively on a Linux host; Windows natively (MSVC) on a Windows host
# make release    dist/<ARTIFACT>-<git describe>-{linux,windows}.zip from the builds that exist, the package CI uploads
# make format     clang-format -i on src/ (CLANG_FORMAT, else PATH, else Visual Studio's C++ Clang tools)
# Recipes are POSIX sh and GNU make 3.81 (GnuWin32's make on Windows runs them in Git Bash's sh).

ifeq ($(OS),Windows_NT)
PYTHON ?= python
else
PYTHON ?= python3
endif

.PHONY: all setup build build-linux build-windows release clean-dist format

all: setup build release

# parent:path, a parent before its children. A submodule already checked out is left as it is, wherever it points.
setup:
	@subs=$$(git config -f .gitmodules --get-regexp '\.path$$' | sed 's/.* /.:/'); \
	for spec in $$subs metamod-source:hl2sdk-manifests metamod-source:third_party/khook; do \
		parent=$${spec%%:*}; sub=$${spec#*:}; \
		dir=$$parent/$$sub; dir=$${dir#./}; \
		[ -e $$dir/.git ] && continue; \
		echo "setup: $$dir (shallow, at the pinned commit)"; \
		git -C $$parent submodule init $$sub && \
		git init -q $$dir && \
		git -C $$dir remote add origin "$$(git -C $$parent config submodule.$$sub.url)" && \
		git -C $$dir fetch -q --depth 1 origin "$$(git -C $$parent rev-parse HEAD:$$sub)" && \
		git -C $$dir checkout -q --detach FETCH_HEAD && \
		git -C $$parent submodule absorbgitdirs $$sub || exit 1; \
	done

build: build-linux build-windows

build-linux:
	@if docker info >/dev/null 2>&1; then \
		docker compose run --rm build; \
	elif [ "$$(uname -s)" = Linux ]; then \
		mkdir -p build && cd build && $(PYTHON) ../configure.py --enable-optimize --symbol-files && ambuild; \
	else \
		echo "build-linux: skipped, docker isn't running and this isn't a Linux host"; \
	fi

build-windows:
ifeq ($(OS),Windows_NT)
	MSYS_NO_PATHCONV=1 cmd.exe /c "$(CURDIR)/mm-utils/build/build-windows.cmd"
else
	@echo "build-windows: skipped, not a Windows host"
endif

# Docker builds into output/, a native build into build/; a Linux package's binary is under bin/linuxsteamrt64, a Windows one's under bin/win64.
release: clean-dist
	@found=0; ver=$$(git describe --tags --always); \
	for plat in linux windows; do \
		if [ $$plat = linux ]; then dirs="output build"; bindir=linuxsteamrt64; else dirs=build; bindir=win64; fi; \
		pkg=; \
		for d in $$dirs; do \
			set -- $$d/package/addons/*/bin/$$bindir/*; \
			if [ -f "$$1" ]; then pkg=$$d/package; bin=$$1; break; fi; \
		done; \
		[ -n "$$pkg" ] || continue; \
		found=1; \
		if [ -n "$$(find src -newer $$bin -type f | head -n 1)" ]; then \
			echo "release: warning, $$bin is older than the sources: run make build"; \
		fi; \
		$(PYTHON) -c "import shutil, sys; print(shutil.make_archive(*sys.argv[1:]))" \
			dist/$(ARTIFACT)-$$ver-$$plat zip $$pkg; \
	done; \
	if [ $$found = 0 ]; then echo "release: no build found, run make build"; exit 1; fi

clean-dist:
	rm -rf dist

format:
	@cf="$(CLANG_FORMAT)"; \
	[ -n "$$cf" ] || cf=$$(command -v clang-format 2>/dev/null); \
	vswhere="/c/Program Files (x86)/Microsoft Visual Studio/Installer/vswhere.exe"; \
	if [ -z "$$cf" ] && [ -f "$$vswhere" ]; then \
		vs=$$("$$vswhere" -latest -products '*' -property installationPath); \
		[ -z "$$vs" ] || cf="$$(cygpath -u "$$vs")/VC/Tools/Llvm/x64/bin/clang-format.exe"; \
		[ -f "$$cf" ] || cf=; \
	fi; \
	if [ -z "$$cf" ]; then echo "format: no clang-format (CLANG_FORMAT, PATH, or Visual Studio's C++ Clang tools)"; exit 1; fi; \
	"$$cf" --version; \
	find src \( -name '*.cpp' -o -name '*.h' \) -exec "$$cf" -i {} +
