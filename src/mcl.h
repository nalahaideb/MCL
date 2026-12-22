#ifndef MCL_H
#define MCL_H
#include <iostream>
#include <vector>
#include <algorithm>
#include <string>
#include <fstream>
#include <unordered_map>
#include <cmath>

//tunable parameters, set from the command line in main.cpp
inline double INFLATE = 1.15;
inline double WEIGHT_THRESHOLD = 1e-5;
inline int TOP_CONN = 20;

class Exception{};

//raw DL formats typically have unstructured nodes and out-of-order node entries, so we take all the raw data that exists in the files and pre-process them by converting their existing ID in the dataset to a local, usable ID via hashtable
inline std::unordered_map<int, int> ID_REMAP;
void insert_node(const int ID);

//vector of vectors of pairs, with each index containing the vector of edges for that node
//in standard DL format (node_to, edge_weight)
class Graph
{
 public:

  Graph(const int n = 0)
  {
    adj_list.resize(n);
    for (int i = 0; i < n; ++i)
    {
      adj_list[i].push_back({i, 1.0});
    }
    std::cout << "[CTOR - GRAPH]: inserted " << n << " nodes\n";
  }

  Graph(const Graph & g)
      :adj_list(g.adj_list)
  {}

  void insert_edge(const int from, const int to, const float weight = 0);

  float sparsity() const;
  float density() const;

  const std::vector< std::pair< int, float > > & operator[](const int i) const;
  std::vector< std::pair< int, float > > & operator[](const int i);

  int size() const;
  int edges() const;

  void normalize(std::vector< std::pair< int, float > > & v);

  void expand(std::vector< float > & weight_list,
              std::vector< int > & active_node,
              const int node_ID);

  void run();
  std::vector< std::vector< std::pair<int, float> > > adj_list;
};

std::ostream & operator<<(std::ostream & cout, const Graph & g);

//reads an edge list: "from to [weight]" per line, space or tab separated,
//lines starting with '#' or '%' are comments, weight defaults to 1.0
Graph file_to_graph(const std::string & file);

void graph_to_file(const Graph & g, const std::string & file);
void supernodes_to_file(const std::vector< std::pair< int, float > > & v,
                        const std::string & file);

//nodes "vote" for the most popular nodes via their edges
std::vector< std::pair< int, float > > supernode_selector(const Graph & g);
std::vector< std::pair< int, float > > supernode_weighting(const std::vector< std::pair< int, int > > & v);

void print_uptime();

#endif
