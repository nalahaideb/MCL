#ifndef GRAPH_LIB_H
#define GRAPH_LIB_H
#include "constant.h"

class Exception{};

//raw DL formats typically have unstructured nodes and out-of-order node entries, so we take all the raw data that exists in the files and pre-process them by converting their existing ID in the dataset to a local, usable ID via hashtable
std::unordered_map<int, int> ID_REMAP;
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
  
  void insert_edge(const int to, const int from, const float weight);
  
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
  
  void inflate(std::vector< float > & v, const std::vector< int > & active);
  
  void run();
  std::vector< std::vector< std::pair<int, float> > > adj_list;
};

std::ostream & operator<<(std::ostream & cout, const Graph & g);

void graph_to_file(const Graph & x);

//nodes "vote" for the most popular nodes via their edges
std::vector< std::pair< int, float > > supernode_selector(const Graph & g);
std::vector< std::pair< int, float > > supernode_weighting(const std::vector< std::pair< int, int > > & v);

void print_uptime();

#endif
