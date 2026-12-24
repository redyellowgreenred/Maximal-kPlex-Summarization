CXX ?= g++
CXXFLAGS ?= -Ofast -std=c++14 -msse4.2 -pthread
CPPFLAGS += -DSINGLE_THETA_SUMMARY_ENTRY_DEDUP=1

SOURCES := Sequential/kPlexEnum.cpp Sequential/mps_star.cpp
HEADERS := $(wildcard Sequential/*.h)

.PHONY: all datasets clean

all: MPS MPSStar toBin

MPS: $(SOURCES) $(HEADERS)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -DMPS_STAR=0 $(SOURCES) $(LDFLAGS) $(LDLIBS) -o $@

MPSStar: $(SOURCES) $(HEADERS)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -DMPS_STAR=1 $(SOURCES) $(LDFLAGS) $(LDLIBS) -o $@

toBin: Sequential/toBin.cpp
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $< $(LDFLAGS) $(LDLIBS) -o $@

datasets: $(patsubst %.xz,%,$(wildcard Dataset/*.bin.xz))

Dataset/%.bin: Dataset/%.bin.xz
	xz -dc $< > $@.tmp && mv $@.tmp $@

clean:
	$(RM) MPS MPSStar toBin
