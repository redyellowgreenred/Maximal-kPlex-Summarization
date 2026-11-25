CXX ?= g++
CXXFLAGS ?= -Ofast -std=c++14 -msse4.2 -pthread
CPPFLAGS += -DSINGLE_THETA_SUMMARY_ENTRY_DEDUP=1

SOURCES := Sequential/kPlexEnum.cpp Sequential/seed_local_anchor.cpp
HEADERS := $(wildcard Sequential/*.h)

.PHONY: all clean

all: PlexEnum PlexEnumSGCS toBin

PlexEnum: $(SOURCES) $(HEADERS)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -DSEED_LOCAL_ANCHOR=0 $(SOURCES) $(LDFLAGS) $(LDLIBS) -o $@

PlexEnumSGCS: $(SOURCES) $(HEADERS)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -DSEED_LOCAL_ANCHOR=1 $(SOURCES) $(LDFLAGS) $(LDLIBS) -o $@

toBin: Sequential/toBin.cpp
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $< $(LDFLAGS) $(LDLIBS) -o $@

clean:
	$(RM) PlexEnum PlexEnumSGCS toBin
