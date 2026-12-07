CXX ?= g++
CXXFLAGS ?= -std=c++17 -Wall -Wextra -Wpedantic
GO ?= go
GCOVR ?= gcovr
CPPCHECK ?= cppcheck
GTEST_DIR ?=
MIN_COVERAGE := 85

SOURCES := $(wildcard CPP/structures/*.cpp CPP/storage/*.cpp)
TESTS := $(wildcard CPP/tests/*.cpp)
HEADERS := $(wildcard CPP/*.h CPP/structures/*.h CPP/storage/*.h)
OBJECTS := $(patsubst CPP/%.cpp,build/%.o,$(SOURCES) $(TESTS))
GO_PACKAGES := ./structures,./lab2_tasks,./storage

ifeq ($(strip $(GTEST_DIR)),)
GTEST_LIBS ?= -lgtest
else
GTEST_LIBS := build/gtest-all.o
$(patsubst CPP/%.cpp,build/%.o,$(TESTS)): CPPFLAGS += -isystem $(GTEST_DIR)/include
endif

.DEFAULT_GOAL := all
.PHONY: all test test-cpp test-go coverage coverage-cpp coverage-go benchmark benchmark-cpp benchmark-go lint lint-cpp lint-go clean

all: test

build/%.o: CPP/%.cpp
	mkdir -p $(@D)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -O0 -g --coverage -MMD -MP -I CPP -c $< -o $@

build/gtest-all.o: $(GTEST_DIR)/src/gtest-all.cc
	mkdir -p $(@D)
	$(CXX) $(CXXFLAGS) -O2 -isystem $(GTEST_DIR)/include -I $(GTEST_DIR) -pthread -c $< -o $@

build/test-gtest: $(OBJECTS) $(filter %.o,$(GTEST_LIBS))
	$(CXX) --coverage $(LDFLAGS) $(OBJECTS) $(GTEST_LIBS) $(LDLIBS) -pthread -o $@

-include $(OBJECTS:.o=.d)

test: test-cpp test-go
test-cpp: build/test-gtest
	./build/test-gtest
test-go:
	cd GO && $(GO) test ./...

coverage: coverage-cpp coverage-go
coverage-cpp: build/test-gtest
	mkdir -p reports/cpp
	find build -name '*.gcda' -delete
	./build/test-gtest
	$(GCOVR) --root . --filter 'CPP/(structures|storage)/' --html-details reports/cpp/index.html --print-summary --fail-under-line $(MIN_COVERAGE) build
coverage-go:
	mkdir -p reports/go
	cd GO && $(GO) test ./tests -coverpkg=$(GO_PACKAGES) -coverprofile=../reports/go/coverage.out
	cd GO && $(GO) tool cover -html=../reports/go/coverage.out -o ../reports/go/source.html
	cd GO && $(GO) run ./cmd/coverage-report ../reports/go

build/lr3_bench: CPP/benchmark.cpp $(SOURCES) $(HEADERS)
	mkdir -p $(@D)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -O2 -I CPP $(LDFLAGS) $(filter %.cpp,$^) $(LDLIBS) -o $@

benchmark: benchmark-cpp benchmark-go
benchmark-cpp: build/lr3_bench
	./build/lr3_bench
benchmark-go:
	cd GO && $(GO) test ./tests -run '^$$' -bench . -benchmem

lint: lint-cpp lint-go
lint-cpp:
	$(CPPCHECK) --quiet --suppress=normalCheckLevelMaxBranches --enable=warning,performance,portability --error-exitcode=1 --std=c++17 -I CPP CPP/structures CPP/storage CPP/benchmark.cpp
lint-go:
	cd GO && $(GO) vet ./...
	@cd GO && unformatted="$$(gofmt -l .)" && if test -n "$$unformatted"; then printf '%s\n' "$$unformatted"; exit 1; fi

clean:
	rm -rf build reports
