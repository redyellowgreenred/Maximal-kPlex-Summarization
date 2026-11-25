#ifndef _BENCH_GRAPH_IO
#define _BENCH_GRAPH_IO

#include <iostream>
#include <stdint.h>
#include <cstring>
#include "config.h"
#include "graph.h"
using namespace std;

namespace kPlexEnum{
  graph<intT> readBinaryGraph(const char *filepath)
  {
      Timer watch1;
      watch1.start();
      FILE *f = utils::open_file(filepath, "rb");

      uintT n, m;
      utils::fread_wall(&n, sizeof(uintT), 1, f);
      utils::fread_wall(&m, sizeof(uintT), 1, f);
      printf("n=%u, m=%u (undirected)\n", n, m);

      uintT *in = newA(uintT, n + m + 2);
      in[0] = n;
      in[1] = m;
      uintT *offset = in + 2;
      uintT *edges = in + 2 + n;

      uintT *degree = newA(uintT, n);
      utils::fread_wall(degree, sizeof(uintT), n, f);

      uintT sum = 0;
      for (uintT i = 0; i < n; i++)
      {
          offset[i] = (i == 0) ? 0 : offset[i - 1] + degree[i - 1];
          utils::fread_wall(edges + offset[i], sizeof(uintT), degree[i], f);
      }

      vertex<intT> *v = newA(vertex<intT>, n);

      parallel_for(uintT i = 0; i < n; i++)
      {
          uintT d = degree[i];
          uintT o = offset[i];
          v[i].degree = d;
          v[i].Neighbors = (intT *)edges + o;
      }
      fclose(f);
      free(degree);
      double readtime = watch1.stop();
      printf("Time of read graph:%.3f\n",readtime);
      return graph<intT>(v, (intT)n, (uintT)m, (intT *)in);
  }

}

#endif
