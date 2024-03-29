mkfile_path := $(abspath $(lastword $(MAKEFILE_LIST)))
current_dir := $(patsubst %/,%,$(dir $(mkfile_path)))
build := ${current_dir}/_build

debug ?= 1


ifeq ($(OS),Windows_NT)
	CMOPT := -G "Visual Studio 17 2022"
	exefile := confusion-engine.exe
	objfile := .obj
	MSVCR_DBG := -DCMAKE_MSVC_RUNTIME_LIBRARY=MultiThreadedDebug
	MSVCR_REL := -DCMAKE_MSVC_RUNTIME_LIBRARY=MultiThreaded
else
	UNAME_S := $(shell uname -s)
	ifeq ($(UNAME_S),Darwin)
        	CMOPT := -G "Ninja"
	else
		CMOPT :=
    	endif
	
	exefile := confusion-engine
	objfile := .o
endif

ifeq (${debug},1) 
	TC := RelWithDebInfo
	CMOPT += -DCMAKE_BUILD_TYPE=$(TC) $(MSVCR_DBG)
else
	TC := Release
	CMOPT += -DCMAKE_BUILD_TYPE=$(TC) $(MSVCR_REL)
endif

LIBS=$(build)/libs


.PHONY: all clean init cleanObj deps allwaydo
.DEFAULT_GOAL := all

init:
	@echo "OS = $(OS), $(UNAME_S)"


$(build)/filament.$(TC): $(build)/filament.tmp/CMakeCache.txt allwaydo
	cmake --install $(build)/filament.tmp --config $(TC) \
		--prefix $(build)/filament.$(TC)

$(build)/filament.tmp/CMakeCache.txt: filament allwaydo
	cmake filament/. -B $(build)/filament.tmp $(CMOPT) \
    -DFILAMENT_SKIP_SAMPLES=ON -DFILAMENT_SUPPORTS_VULKAN=ON \
    -DFILAMENT_SKIP_SDL2=ON 
	cmake --build $(build)/filament.tmp --config $(TC) --parallel

deps: init $(build)/filament.$(TC)

 
$(build)/CMakeCache.txt: CMakeLists.txt
	cmake -B $(build)/ $(CMOPT) -DCMAKE_PREFIX_PATH="$(LIBS)"
	touch $(build)/CMakeCache.txt
	@echo ">>" Configuration over.

$(build)/$(TC)/$(exefile): $(build)/CMakeCache.txt allwaydo
	cmake --build $(build)/ --config $(TC) --parallel
	@echo ">>" Build over.


main: init $(build)/$(TC)/$(exefile)
	@ls --block-size=M -l "$(build)/$(TC)/$(exefile)"
	@echo ">>" OK

all: main 

allwaydo:
	
cleanObj:
	find "$(build)/filament.tmp" | grep $(objfile) | xargs rm

clean:
	rm -rf $(build)