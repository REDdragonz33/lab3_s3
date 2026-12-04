CXX ?= g++
CXXFLAGS ?= -std=c++17 -Wall -Wextra -Wpedantic
GO ?= go
GCOV ?= gcov
LCOV ?= lcov
GENHTML ?= genhtml
CPPCHECK ?= cppcheck
GTEST_LIBS ?= -lgtest
BOOST_TEST_LIBS ?= -lboost_unit_test_framework
CATCH2_CFLAGS ?= $(shell pkg-config --cflags catch2-with-main 2>/dev/null)
CATCH2_LIBS ?= $(shell pkg-config --libs catch2-with-main 2>/dev/null)

BUILD_DIR := build
CPP_DIR := CPP
CPP_STRUCTURES := $(wildcard $(CPP_DIR)/structures/*.cpp)
CPP_STORAGE := $(wildcard $(CPP_DIR)/storage/*.cpp)
CPP_OBJECTS := $(patsubst $(CPP_DIR)/%.cpp,$(BUILD_DIR)/%.o,$(CPP_STRUCTURES) $(CPP_STORAGE))
CPP_TESTS := $(addprefix $(BUILD_DIR)/test-,gtest boost catch2)
GO_COVER_PACKAGES := lab2_go/structures,lab2_go/lab2_tasks,lab2_go/storage
MIN_COVERAGE := 85

.PHONY: all test test-cpp test-go coverage coverage-cpp coverage-go benchmark benchmark-cpp benchmark-go lint lint-cpp lint-go clean
all: test

$(BUILD_DIR)/%.o: $(CPP_DIR)/%.cpp
	mkdir -p $(@D)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -O0 -g --coverage -MMD -MP -I$(CPP_DIR) -c $< -o $@

$(BUILD_DIR)/tests/catch2_tests.o: CPPFLAGS += $(CATCH2_CFLAGS)

$(BUILD_DIR)/test-gtest: $(BUILD_DIR)/main.o $(CPP_OBJECTS)
	$(CXX) --coverage $(LDFLAGS) $^ $(GTEST_LIBS) $(LDLIBS) -pthread -o $@

$(BUILD_DIR)/test-boost: $(BUILD_DIR)/tests/boost_tests.o $(CPP_OBJECTS)
	$(CXX) --coverage $(LDFLAGS) $^ $(BOOST_TEST_LIBS) $(LDLIBS) -pthread -o $@

$(BUILD_DIR)/test-catch2: $(BUILD_DIR)/tests/catch2_tests.o $(CPP_OBJECTS)
	$(CXX) --coverage $(LDFLAGS) $^ $(CATCH2_LIBS) $(LDLIBS) -pthread -o $@

-include $(CPP_OBJECTS:.o=.d) $(BUILD_DIR)/main.d $(BUILD_DIR)/tests/boost_tests.d $(BUILD_DIR)/tests/catch2_tests.d

test: test-cpp test-go
test-cpp: $(CPP_TESTS)
	@set -e; for suite in $(CPP_TESTS); do ./$$suite; done

test-go:
	cd GO && $(GO) test ./...

coverage: coverage-cpp coverage-go
coverage-cpp: $(CPP_TESTS)
	mkdir -p reports/cpp
	find $(BUILD_DIR) -type f -name '*.gcda' -delete
	$(MAKE) test-cpp
	$(LCOV) --quiet --capture --directory $(BUILD_DIR) --base-directory "$(CURDIR)" --gcov-tool "$(GCOV)" \
	    --branch-coverage --include "$(CURDIR)/CPP/structures/*" --include "$(CURDIR)/CPP/storage/*" \
	    --output-file $(BUILD_DIR)/coverage.info
	$(GENHTML) --branch-coverage --flat --legend --prefix "$(CURDIR)" --title "C++ coverage" \
	    --output-directory reports/cpp $(BUILD_DIR)/coverage.info
	rm -f reports/cpp/cmd_line
	$(LCOV) --summary $(BUILD_DIR)/coverage.info --branch-coverage --fail-under-lines $(MIN_COVERAGE)

coverage-go:
	mkdir -p reports/go
	cd GO && $(GO) test ./tests -coverpkg=$(GO_COVER_PACKAGES) -coverprofile=../reports/go/coverage.out
	cd GO && $(GO) tool cover -html=../reports/go/coverage.out -o ../reports/go/source.html
	cd GO && $(GO) run ./cmd/coverage-report ../reports/go

$(BUILD_DIR)/lr3_bench: $(CPP_DIR)/benchmark.cpp $(CPP_STRUCTURES) $(wildcard $(CPP_DIR)/structures/*.h)
	mkdir -p $(@D)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -O2 $(LDFLAGS) $(filter %.cpp,$^) $(LDLIBS) -o $@

benchmark: benchmark-cpp benchmark-go
benchmark-cpp: $(BUILD_DIR)/lr3_bench
	./$(BUILD_DIR)/lr3_bench
benchmark-go:
	cd GO && $(GO) test ./tests -run '^$$' -bench . -benchmem

lint: lint-cpp lint-go
lint-cpp:
	$(CPPCHECK) --check-level=exhaustive --enable=warning,performance,portability --error-exitcode=1 \
	    --std=c++17 -I$(CPP_DIR) $(CPP_DIR)/structures $(CPP_DIR)/storage
lint-go:
	cd GO && $(GO) vet ./...

clean:
	rm -rf $(BUILD_DIR) reports
