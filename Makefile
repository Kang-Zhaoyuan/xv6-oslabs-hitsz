.PHONY: all grade clean
VARIANT ?= $(shell cat LAB5_VARIANT)
all:
	cmake -S fs/newfs -B fs/newfs/build -DCMAKE_BUILD_TYPE=Debug
	cmake --build fs/newfs/build -j2
grade: all
	bash scripts/grade.sh $(VARIANT)
clean:
	cmake --build fs/newfs/build --target clean
