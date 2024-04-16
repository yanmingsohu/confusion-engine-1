d ?= 1
debug ?= $(d)

ifeq (${debug},1) 
	TC := RelWithDebInfo
else
	TC := Release
endif

ifeq ($(OS),Windows_NT)
	exefile := confusion-engine.exe
	matfmt  := vulkan
else
	UNAME_S := $(shell uname -s)
  UNAME_P := $(shell uname -p)
  OS := $(UNAME_S).$(UNAME_P)
	ifeq ($(UNAME_S),Darwin)
    exefile := confusion-engine
		matfmt  := opengl
	else
    exefile := confusion-engine
		matfmt  := vulkan
  endif
endif


GDATA := confusion-engine-data
MATP := $(GDATA)/material
MATC := ../_build/filament.$(TC)/bin/matc
SRC_MAT := $(shell ls ../filament/samples/materials/)
BUILD_MAT := $(patsubst %.mat, $(MATP)/%.filamat, $(SRC_MAT))

MATP2 := $(GDATA)/material2
SRC_MAT2 := $(shell ls $(MATP2)/*.mat)
BUILD_MAT2 := $(patsubst %.mat, %.filamat, $(SRC_MAT2))

#-PfeatureLevel=0 -t 
#--api [opengl(default), vulkan, metal, all]
MATC_FLAGS := -PstereoscopicType=instanced --api $(matfmt)


.PHONY: help mat dpk gpk run clean waitmsg helpc
.DEFAULT_GOAL := help

help:
	@echo $(OS)
	@echo " make mat      -- Build material"
	@echo " make dpk      -- Build game data package 'game.1'"
	@echo " make gpk      -- Build debug game package 'game1-$(OS).tgz'"
	@echo " make run      -- run "
	@echo " make rundbg   -- run with debugger"
	@echo " make clean    -- delete generated files"
	@echo " make d=0 <T>  -- target with release"
	@echo " make d=1 <T>  -- target with debug(default)"
	@echo " make help (default)"


waitmsg:
	@echo It may take a long time...
  
$(MATP2)/%.filamat: $(MATP2)/%.mat
	$(MATC) ${MATC_FLAGS} -o $@ $<
	@echo Complie $< To $@ OK.

$(MATP)/%.filamat: ../filament/samples/materials/%.mat
	$(MATC) ${MATC_FLAGS} -o $@ $<
	@echo Complie $< To $@ OK.

$(MATP):
	mkdir -p $@

mat: $(MATP) waitmsg $(BUILD_MAT) $(BUILD_MAT2)
	cp -fv ../_build/filament.conf/filament/generated/material/* $(MATP)
	@echo Build material OK


dpk:
	# tar -czf game.1 -C ./$(GDATA) .
	(cd ./$(GDATA) && zip -ru ../game.1 *)

gpk:
	tar -vczf game1-$(OS).tgz -C ./ $(GDATA) -C ../_build/$(TC)/ $(exefile)

run:
	../_build/$(TC)/$(exefile)

rundbg:
	lldb ../_build/$(TC)/$(exefile) -o 'run'

clean:
	rm -f game1-$(OS).tgz game.1
	rm -f $(GDATA)/material/*.filamat 
	rm -f $(GDATA)/material2/*.filamat 

helpc:
	$(MATC) --help