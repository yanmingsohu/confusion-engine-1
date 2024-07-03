mkfile_path := $(abspath $(lastword $(MAKEFILE_LIST)))
current_dir := $(patsubst %/,%,$(dir $(mkfile_path)))
build_dir := _build
build := ${current_dir}/$(build_dir)

d ?= 1
debug ?= $(d)


ifeq ($(OS),Windows_NT)
	CMOPT := -G "Visual Studio 17 2022"
	exefile := confusion-engine.exe
	objfile := -e '\.obj$$' -e '\.pch$$' -e '\.ifc$$' -e '\.pdb$$' -e '\.ilk$$' 
	MSVCR_DBG := -DCMAKE_MSVC_RUNTIME_LIBRARY=MultiThreadedDebug
	MSVCR_REL := -DCMAKE_MSVC_RUNTIME_LIBRARY=MultiThreaded
	Find := cmd /C dir /S /B 
else
	UNAME_S := $(shell uname -s)
	ifeq ($(UNAME_S),Darwin)
    CMOPT := -G "Ninja"
		OS := Apple
	else
		CMOPT :=
  endif
	
	exefile := confusion-engine
	objfile := -e "\.o$$" -e "\.a$$"
	Find := find
endif

ifeq (${debug},1) 
	TC := RelWithDebInfo
	CMOPT += -DCMAKE_BUILD_TYPE=$(TC) $(MSVCR_DBG)
else
	TC := Release
	CMOPT += -DCMAKE_BUILD_TYPE=$(TC) $(MSVCR_REL)
endif

LIBS=$(build)/libs


VF := core/version_auto.h
VA := `cat $(VF) | cut -d' ' -f1`
VA += `cat $(VF) | cut -d' ' -f2`
Vx := `cat $(VF) | cut -d' ' -f3`
VA += $(shell echo $$(($(Vx)+1)) )


.PHONY: all clean init cleanall deps allwaydo inc_version help
.DEFAULT_GOAL := all

help:
	@echo " make main     -- (default) build engine"
	@echo " make deps     -- build dependent libraries"	
	@echo " make clean    -- delete dependent libraries not used file"	
	@echo " make cleanAll -- delete all generated files"	
	@echo " make d=0 <T>  -- target with release"
	@echo " make d=1 <T>  -- target with debug(default)"
	@echo " make help"


init:
	@echo "OS = $(OS), $(UNAME_S)"

# format: [N : D1 D2]
# $@ = N, $< = D1, $^ = D1 D2
# see: https://www.gnu.org/software/make/manual/html_node/Automatic-Variables.html
#
# Define variables in the target: `target: A:=1`
# Variables can only be valid in the current target and dependent targets.
#
configuration.% : %
	cmake $</. -B $(build)/$<.conf $(CMOPT) $(CM_DEF)

build.% : % configuration.%
	cmake --build $(build)/$<.conf --config $(TC) --parallel

install.% : % build.%
	cmake --install $(build)/$<.conf --config $(TC) --prefix $(build)/$<.$(TC)

lib.% : % install.%
	@echo ">>" Build library $<


lib.filament : CM_DEF := -DFILAMENT_SKIP_SAMPLES=ON
lib.filament : CM_DEF += -DFILAMENT_SUPPORTS_VULKAN=ON 
lib.filament : CM_DEF += -DFILAMENT_SKIP_SDL2=ON 
deps: init lib.filament


inc_version: $(VF)
	@echo $(VA) > $(VF)

 
$(build)/CMakeCache.txt: CMakeLists.txt
	cmake -B $(build)/ $(CMOPT) -DCMAKE_PREFIX_PATH="$(LIBS)"
	touch $(build)/CMakeCache.txt
	@echo ">>" Configuration over.

$(build)/$(TC)/$(exefile): $(build)/CMakeCache.txt allwaydo
	cmake --build $(build)/ --config $(TC) --parallel
	@echo ">>" Build over.


main: init $(build)/$(TC)/$(exefile)
	@ls -lah "$(build)/$(TC)/$(exefile)"
	@echo ">>" OK

all: main inc_version

allwaydo:
	@echo wait...

# find big file:
# du -a _build | sort -n -r | head -n 20
clean.%: $(build)/%.conf
	find "$<" | grep $(objfile) | xargs rm
	@echo ">>" scan over: $<
	
clean: clean.filament
	@echo ">>" Clean library over.

cleanall:
	rm -rf $(build) 
