d ?= 1
debug ?= $(d)

ifeq (${debug},1) 
	TC := RelWithDebInfo
else
	TC := Release
endif

ifeq ($(OS),Windows_NT)
	exefile := confusion-engine.exe
else
	UNAME_S := $(shell uname -s)
	ifeq ($(UNAME_S),Darwin)
    OS := MacOS
	else
		OS := Linux
  endif
	exefile := confusion-engine
endif


GDATA := confusion-engine-data
MATP := $(GDATA)/material
MATC := ../_build/filament.$(TC)/bin/matc
SRC_MAT := $(shell ls ../filament/samples/materials/)
BUILD_MAT := $(patsubst %.mat, $(MATP)/%.filamat, $(SRC_MAT))
#-PfeatureLevel=0 -t
MATC_FLAGS := -PstereoscopicType=instanced 


.PHONY: help mat dpk gpk run clean waitmsg
.DEFAULT_GOAL := help

help:
	@echo $(OS)
	@echo " make mat      -- Build material"
	@echo " make dpk      -- Build game data package 'game.1'"
	@echo " make gpk      -- Build debug game package 'game1.tgz'"
	@echo " make run      -- run "
	@echo " make clean    -- delete generated files"
	@echo " make d=0 <T>  -- target with release"
	@echo " make d=1 <T>  -- target with debug(default)"
	@echo " make help (default)"


waitmsg:
	@echo It may take a long time...

$(MATP)/%.filamat: ../filament/samples/materials/%.mat
	$(MATC) ${MATC_FLAGS} -o $@ $<
	@echo Complie $< To $@ OK.

$(MATP):
	mkdir -p $@

mat: $(MATP) waitmsg $(BUILD_MAT)
	cp -fuv ../_build/filament.conf/filament/generated/material/* $(MATP)
	@echo Build material OK


dpk:
	# tar -czf game.1 -C ./$(GDATA) .
	(cd ./$(GDATA) && zip -ru ../game.1 *)

gpk:
	tar -vczf game1.tgz -C ./ $(GDATA) -C ../_build/$(TC)/ $(exefile)

run:
	../_build/$(TC)/$(exefile)

clean:
	rm -f game1.tgz game.1

t:
	@echo $(BUILD_MAT)