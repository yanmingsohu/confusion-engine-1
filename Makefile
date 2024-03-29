mkfile_path := $(abspath $(lastword $(MAKEFILE_LIST)))
current_dir := $(patsubst %/,%,$(dir $(mkfile_path)))
build := ${current_dir}/_build

debug ?= 1


ifeq ($(OS),Windows_NT)
	# VS_BUILD := ${ProgramFiles}\Microsoft Visual Studio\2022\Community
	# INIT_VS := ${VS_BUILD}\VC\Auxiliary\Build\vcvars64.bat
	# ifeq ($(VSCMD_VER),)
	# 	message := First Run "\"${INIT_VS}\""
	# endif
	CMOPT := -G "Visual Studio 17 2022"
	exefile := confusion-engine.exe
	objfile := .obj
	MSVCR_DBG := -DCMAKE_MSVC_RUNTIME_LIBRARY=MultiThreadedDebug
	MSVCR_REL := -DCMAKE_MSVC_RUNTIME_LIBRARY=MultiThreaded
else
	message := "OS = $(OS)"
	CMOPT :=
	exefile := confusion-engine
	objfile := .obj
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
	@echo ${message}


$(build)/filament.$(TC): $(build)/filament.tmp/CMakeCache.txt allwaydo
	cmake --install $(build)/filament.tmp --config $(TC) \
		--prefix $(build)/filament.$(TC)

$(build)/filament.tmp/CMakeCache.txt: filament allwaydo
	cmake filament/. -B $(build)/filament.tmp $(CMOPT) \
    -DFILAMENT_SKIP_SAMPLES=ON -DFILAMENT_SUPPORTS_VULKAN=ON \
    -DFILAMENT_SKIP_SDL2=ON 
	cmake --build $(build)/filament.tmp --config $(TC) --parallel

deps: $(build)/filament.$(TC)


# $(build)/bullet3.$(TC): $(build)/bullet3.tmp/CMakeCache.txt allwaydo
# 	cmake --install $(build)/bullet3.tmp --config $(TC) \
# 		--prefix $(LIBS)
#
# $(build)/bullet3.tmp/CMakeCache.txt: bullet3 allwaydo
# 	cmake bullet3/. -B $(build)/bullet3.tmp $(CMOPT) -DINSTALL_LIBS=ON
# 	cmake --build $(build)/bullet3.tmp --config $(TC) --parallel
#
# deps: init $(build)/bullet3.$(TC)

 
$(build)/CMakeCache.txt: CMakeLists.txt
	cmake -B $(build)/ $(CMOPT) -DCMAKE_PREFIX_PATH="$(LIBS)"
	touch $(build)/CMakeCache.txt
	@echo ">>" Configuration over.

$(build)/$(TC)/$(exefile): $(build)/CMakeCache.txt allwaydo
	cmake --build $(build)/ --config $(TC) --parallel
	@echo ">>" Build over.


main: init $(build)/$(TC)/$(exefile)
	@ls -l "$(build)/$(TC)/$(exefile)"
	@echo ">>" OK

all: main 

allwaydo:
	
cleanObj:
	find "$(build)/filament.tmp" | grep $(objfile) | xargs rm

clean:
	rm -rf $(build)