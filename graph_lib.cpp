#include "graph_lib.h"

// ░██████╗░██████╗░░█████╗░██████╗░██╗░░██╗░██████╗
// ██╔════╝░██╔══██╗██╔══██╗██╔══██╗██║░░██║██╔════╝
// ██║░░██╗░██████╔╝███████║██████╔╝███████║╚█████╗░
// ██║░░╚██╗██╔══██╗██╔══██║██╔═══╝░██╔══██║░╚═══██╗
// ╚██████╔╝██║░░██║██║░░██║██║░░░░░██║░░██║██████╔╝
// ░╚═════╝░╚═╝░░╚═╝╚═╝░░╚═╝╚═╝░░░░░╚═╝░░╚═╝╚═════╝░

//returns a VECTOr
inline const std::vector< std::pair< int, float > > & Graph::operator[](const int i) const
{
  if (i >= 0 && i < adj_list.size())
    return adj_list[i];
  else
  {
    std::cout << "[ OPERATOR[] ]: OUT OF BOUNDS\n";
    Exception e;
    throw e;
  }
}

inline std::vector< std::pair< int, float > > & Graph::operator[](const int i)
{
  if (i >= 0 && i < adj_list.size())
    return adj_list[i];
  else
  {
    std::cout << "[ OPERATOR[] ]: OUT OF BOUNDS\n";
    Exception e;
    throw e;
  }
}

//need to insert nodes/edges potentially out of order, verify later in pyvis
inline void Graph::insert_edge(const int to, const int from, const float weight = 0)
{
  if (to < 0 || to > adj_list.size() || from < 0 || from > adj_list.size())
  {
    std::cout << "[GRAPH - INSERT_EDGE]: NON-EXISTENT NODE(s) FROM ="
              << from << ", to =" << to << ", WEIGHT = " << weight <<  std::endl;
    Exception e; throw e;
  }
  else
  {
    adj_list[from].push_back({to, weight});
  }
}

inline float Graph::sparsity() const
{
  return -1;
}

inline float Graph::density() const
{
  return 1 - sparsity();
}

//bring all values down to floats that sum to 1
inline void Graph::normalize(std::vector< std::pair< int, float > > & v)
{
  // std::cout << "[NORMALIZE]: STARTING NORMALIZE\n";
  double sum = 0;
  for (int i = 0; i < v.size(); ++i)
  {
    sum += v[i].second;
  }
  // double sw = 0;
  for (int i = 0; i < v.size(); ++i)
  {
    v[i].second /= sum;
    // sw += v[i].second;
  }
}

//
inline void Graph::inflate(std::vector< float > & v, const std::vector< int > & active)
{
  for (int idx = 0; idx < active.size(); ++idx)
    v[active[idx]] = std::pow(active[idx], INFLATE); //v[active[idx]] * v[active[idx]];
}

//accumulation of edges traversing from node i -> node k -> node j
inline void Graph::expand(std::vector< float > & weight_list, std::vector< int > & active_node, const int node_ID)
{
  //iterate over "nodes", not really nodes anymore though :^(
  //this is my n, or <ID, weight> set S, list of neighbors of n
  const auto & edge_list = adj_list[node_ID];
  
  //nodes nneighbors
  for (int k = 0; k < edge_list.size(); ++k)
  {
    //this is the "weight" from (node k -> node j) in <ID, weight>
    float to_weight = edge_list[k].second;
    const auto & X = adj_list[edge_list[k].first];
    
    //neighbor of neighbors
    for (int j = 0; j < X.size(); ++j)
    {
      // std::cout << "weight " << weight_list[X[j].first] << std::endl;
      //for lookup table, mark active
      if (weight_list[X[j].first] == 0)
        active_node.push_back(X[j].first);
      //compound 2-step traversal weights and add to new edge set of current node
      weight_list[X[j].first] += to_weight * X[j].second;
    }
  }
}


inline void Graph::run()
{
  std::cout << "[RUN]: STARTING ITERATION\n";
  std::vector< std::vector< std::pair< int,float > > > ret(adj_list.size());
  std::vector< float > weight_list(adj_list.size(), 0.0f);
  std::vector< int > active_node;

  //EXPAND 
  for (int i = 0; i < adj_list.size(); ++i)
  {
    expand(weight_list, active_node, i);

    for (int idx : active_node)
      ret[i].push_back({idx, weight_list[idx]});

    for (int idx : active_node)
      weight_list[idx] = 0.0f;
    active_node.clear();
  }

  //INFLATE
  for (int i = 0; i < ret.size(); ++i)
  {
    float sum = 0.0f;
    for (auto & [j, w] : ret[i])
    {
      w = std::pow(w, INFLATE);
      sum += w;
    }

    //NORMALIZE - PRUNE
    std::vector< std::pair< int,float> > pruned;
    pruned.reserve(ret[i].size());
    for (auto & [j, w] : ret[i])
    {
      w /= sum;
      if (w >= WEIGHT_THRESHOLD)
        pruned.push_back({j, w});
    }

    //GET TOP-K CLUSTERS
    int k = (pruned.size() < TOP_CONN ? pruned.size() : TOP_CONN);

    //sort makes this run really slow, i can guarantee the top k elements will be lesser than the node size so only sort some of them
    //paper mentions this is more effective as well and im not writing heap select on top of all this
    std::partial_sort(pruned.begin(), pruned.begin() + k, pruned.end(),
                      [](const auto& a, const auto& b){ return a.second > b.second; });
    pruned.resize(k);

    ret[i] = pruned;
  }

  //update to continue iterations with sparser list
  adj_list = ret;
}

//subtract this resulting number by the total # of nodes to offset the addition of self-loop
inline int Graph::edges() const
{
  int total = 0;
  for (int i = 0; i < adj_list.size(); ++i)
  {
    total += adj_list[i].size();
  }
  return total;
}

inline int Graph::size() const
{
  return adj_list.size();
}

// ██╗░░██╗███████╗██╗░░░░░██████╗░███████╗██████╗░░██████╗
// ██║░░██║██╔════╝██║░░░░░██╔══██╗██╔════╝██╔══██╗██╔════╝
// ███████║█████╗░░██║░░░░░██████╔╝█████╗░░██████╔╝╚█████╗░
// ██╔══██║██╔══╝░░██║░░░░░██╔═══╝░██╔══╝░░██╔══██╗░╚═══██╗
// ██║░░██║███████╗███████╗██║░░░░░███████╗██║░░██║██████╔╝
// ╚═╝░░╚═╝╚══════╝╚══════╝╚═╝░░░░░╚══════╝╚═╝░░╚═╝╚═════╝░

std::ostream & operator<<(std::ostream & cout, const Graph & g)
{
  int single = 0;
  for (int i = 0; i < g.size(); ++i)
    if (g[i].size() <=1)
      ++single;
  cout << "((GRAPH:"  
       << " NODES = " << g.size() <<", WITHOUT SINGLETONS = " << g.size() - single
       << ", EDGES = " << g.edges()
       << "))\n";
  return cout;
}

//input files that SHOULD be unified as either DL format (node, node, edge)
//or formatted as graph.e (node, node), graph.v (node) entries
//idk if ill do that second format just yet
inline Graph file_to_graph(const std::string & file, const std::string & original_graph)
{
  std::cout << "[FILE_TO_GRAPH]: IMPORTING DATA FROM " << file << std::endl;
  std::fstream og_graph;
  std::fstream graph_layout;
  std::string line;
  
  graph_layout.open(file, std::ios::in);
  og_graph.open(original_graph, std::ios::out);
  
  if (graph_layout.is_open())
  {
    //preprocessing step, get all node IDs from file in DL format (node, node, weight)
    while (std::getline(graph_layout, line))
    {
      int node_from = std::stoi(line.substr(0, line.find(' ')));
      insert_node(node_from);
    }
    graph_layout.close();
    std::cout << "[FILE_TO_GRAPH]: ID_REMAP SIZE = " << ID_REMAP.size() << std::endl;

    //add self-edges and create graph
    Graph ret(ID_REMAP.size());
    
    //open again, this time scanning for edges now that we know how many nodes we have
    //if theres a better method, something to reset the line counter use that here    
    graph_layout.open(file, std::ios::in);
    while (std::getline(graph_layout, line))
    {
      int node_from = std::stoi(line.substr(0, line.find(' ')));
      line = line.substr(line.find(' '), line.size() - line.find(' '));
      line = line.substr(1, line.size() - 1);
      int node_to = std::stoi(line.substr(0, line.find(' ')));
      line = line.substr(line.find(' '), line.size() - line.find(' '));
      line = line.substr(1, line.size() - 1);
      float weight = std::stof(line.substr(0, line.find(' ')));
      ret.insert_edge(ID_REMAP[node_from], ID_REMAP[node_to], weight);
      //write to local for comparison
      og_graph << node_from << ' ' << node_to << ' ' << weight << '\n';
    }
    
    for (int i = 0; i < ret.size(); ++i)
      ret.normalize(ret[i]);
    return ret;
  }
  else
  {
    std::cout << "[FILE_TO_GRAPH]: NO FILE \"" << file << "\" DETECTED\n";
    Exception e; throw e;
  }
}

inline void graph_to_file(const Graph & g, const std::string & file)
{
  std::cout << "[GRAPH_TO_FILE]: EXPORTING DATA\n";
    
  std::unordered_map<int,int> reverse_remap;
  for (const auto & [file_ID, local_ID] : ID_REMAP)
    reverse_remap[local_ID] = file_ID;
  
  std::fstream graph_layout;
  graph_layout.open(file, std::ios::out);

  if (graph_layout.is_open())
  {
    int total_entries = 0;
    for (int i = 0; i < g.size(); ++i)
    {
      //skip nodes with no reverse mapping
      auto src = reverse_remap.find(i);
      if (src == reverse_remap.end()) continue;

      const auto & edge_list = g.adj_list[i];
      for (int k = 0; k < (int)edge_list.size(); ++k)
      {
        //self-loop ignore
        if (edge_list[k].first == i) continue;

        auto dst = reverse_remap.find(edge_list[k].first);
        if (dst == reverse_remap.end()) continue;

        graph_layout << src->second << ' ' 
                     << dst->second << ' '
                     << edge_list[k].second << '\n';
        ++total_entries;
      }
    }
    std::cout << "[GRAPH_TO_FILE]: wrote " << total_entries
              << " (node, node, edge) entries to file\n";
  }
  else
  {
    std::cout << "[GRAPH_TO_FILE]: NO FILE " << file << " DETECTED\n";
  }
}

inline void supernodes_to_file(std::vector< std::pair< int,float > > & v,
                               const std::string & file)
{
  std::cout << "[SUPERNODES_TO_FILE]: EXPORTING DATA\n";

  //local_ID to file_ID
  std::unordered_map<int,int> reverse_remap;
  for (const auto & [file_ID, local_ID] : ID_REMAP)
    reverse_remap[local_ID] = file_ID;

  std::fstream node_layout;
  node_layout.open(file, std::ios::out);
  
  if (node_layout.is_open())
  {
    for (int i = 0; i < (int)v.size(); ++i)
    {
      int local_ID = v[i].first;
      float weight = v[i].second;
      
      auto it = reverse_remap.find(local_ID);
      if (it != reverse_remap.end())
        node_layout << it->second << ' ' << weight << '\n';
      else
        std::cout << "[SUPERNODES_TO_FILE]: NO file_ID FOUND FOR local_ID " << local_ID << "\n";
    }
    std::cout << "[SUPERNODES_TO_FILE]: wrote " << v.size()
              << " SUPER nodes to file\n";
  }
}

inline std::vector<std::pair<int, float>> supernode_selector(const Graph& g)
{
    std::cout << "[SUPERNODE_SELECTOR]: BEGIN PRUNING SUPERNODES\n";

    //collect self-loop weight and in-degree
    std::vector< int > in_degree(g.size(), 0);
    std::vector< float > self_loop(g.size(), 0.0);

    for (int i = 0; i < g.size(); ++i)
      for (const auto & [dst, w] : g[i])
      {
        if (dst == i)
          self_loop[i] = w;
        else
          in_degree[dst]++;
      }
    
    //self-loop = 1.0 has to be a supernode after at least 1 iteration sim checking those 
    //in-degree > 1 = cant be singleton past 1 iteration
    constexpr float SELF_LOOP_MIN = 0.999f;
    constexpr int IN_DEGREE_MIN = 2;

    std::vector< std::pair< int, int > > tally;
    for (int i = 0; i < g.size(); ++i)
      if (self_loop[i] >= SELF_LOOP_MIN && in_degree[i] >= IN_DEGREE_MIN)
        tally.push_back({i, in_degree[i]});
    
    std::cout << "[SUPERNODE_SELECTOR]: SELF_LOOP >= " << SELF_LOOP_MIN
              << " AND IN_DEGRE >=" << IN_DEGREE_MIN
              << " -> " << tally.size() << " CLUSTER NODES\n";

    //the graph didn't cluster AGAIN
    if (tally.empty())
    {
      std::cout << "[SUPERNODE_SELECTOR]: !!!!!!! graph did not cluster.\n"
                << " mean_self_loop=" << self_loop[0] << "\n"
                << "  r=" << INFLATE
                << " threshold=" << WEIGHT_THRESHOLD
                << " top_conn=" << TOP_CONN << "\n";
      return {};
    }

    std::sort(tally.begin(), tally.end(),
              [](const auto& a, const auto& b){ return a.second > b.second; });

    constexpr int MAX_SUPERNODES = 500;
    if (tally.size() > MAX_SUPERNODES)
    {
      std::cout << "[SUPERNODE_SELECTOR]: CUTOFF " << tally.size()
                << " -> " << MAX_SUPERNODES << "\n";
      tally.resize(MAX_SUPERNODES);
    }
    
    std::vector< std::pair< int, float > > weights = supernode_weighting(tally);
    
    return weights;
}

//calculate the % weight of each supernode (div supernode edge ct by sum)
inline std::vector< std::pair< int, float > > supernode_weighting(const std::vector< std::pair< int, int > > & v)
{
  std::cout << "[SUPERNODE_WEIGHTING]: BEGIN ASSIGNING WEIGHTS TO SUPERNODES\n";
  float sum = 0;
  std::vector< std::pair< int, float > > weights;
  
  for (int i = 0; i < v.size(); ++i)
  {
    sum += v[i].second;
  }  
  for (int i = 0; i < v.size(); ++i)
    // {
    weights.push_back({v[i].first, v[i].second / sum});
  // std::cout << "NODE " << weights[i].first << " WEIGHT = " << weights[i].second << std::endl;
  // }
  return weights;
}

//for printing with graphviz, only selects nodes that have an edge to nodes that exist within the supernodes.txt file
inline void combine_supernode_graph(const std::string & nodes_file,
                                    const std::vector< int > & cluster_nodes,
                                    const std::string & combined_file)
{
  //should really just make this an existing entity instead of recreating it all the time
  std::unordered_map<int,int> reverse_remap;
  for (const auto & [file_ID, local_ID] : ID_REMAP)
    reverse_remap[local_ID] = file_ID;
  
  //regular node ID -> supernode/cluster ID
  std::vector< std::pair< int, int > > matches;
  
  //get entries from nodes_file, if not found in the table then skip
  std::fstream combined;
  std::string line;
  
  combined.open(nodes_file, std::ios::in);
  
  if (combined.is_open())
  {
    //preprocessing step, get all node IDs from file in DL format (node, node, weight)
    while (std::getline(combined, line))
    {
      int node_from = std::stoi(line.substr(0, line.find(' ')));
      line = line.substr(line.find(' '), line.size() - line.find(' '));
      line = line.substr(1, line.size() - 1);
      int node_to = std::stoi(line.substr(0, line.find(' ')));
      auto it = reverse_remap.find(node_to);
      
      //get fileID from localID, add to matches vector
      if (it != reverse_remap.end())
        matches.push_back({node_from, node_to});
    }
  }
  
  //write nodes w edges to file  
  std::fstream output;
  output.open(combined_file, std::ios::out);  
  
  if (output.is_open())
    for (const auto & [from, to] : matches)
      output << from << " " << to << '\n';
}

inline std::string select_dataset()
{
  int selection = -1;

  while (selection < 0)
  {
    std::cout << "[ select dataset to test with ]\n\n";    
    for (int i = 0; i < datasets.size(); ++i)
      std::cout << i << ": " << datasets[i] << "\n\n";
    // for (int i = 0; i < syndata.size(); ++i)
    //   std::cout << i + datasets.size() << ": " << syndata[i] << "\n\n";
    
    std::cin >> selection;
    
    if (selection < 0)
      std::cout << "[SELECT_DATASET]: INVALID SELECTION '" << selection << "'\n\n";
  }
    
  return (selection <= datasets.size() ? dir_string + datasets[selection] : test_string + syndata[selection - syndata.size()]);
}

void print_uptime()
{
  struct timespec ts;
  if (clock_gettime(CLOCK_MONOTONIC, &ts) == 0)
  {
    double elapsed_seconds = ts.tv_sec + ts.tv_nsec / 1e9;
    std::cout << "[PRINT_UPTIME]: " << elapsed_seconds << " cycles" << std::endl;
  }
}

//verification of supernode edge weights
float sum_edge_weights(const std::vector< std::pair< int, float > > & v)
{
  float sum = 0;
  for (int i = 0; i < v.size(); ++i)
    sum += v[i].second;
  return sum;
}

inline int min(const float x, const float y)
{
  return (x > y ? y : x);
}

inline int max(const float x, const float y)
{
  return (x > y ? x : y);
}

inline void insert_node(const int ID)
{
  if (ID_REMAP.find(ID) == ID_REMAP.end())
  {
    ID_REMAP.insert({ID, ID_REMAP.size()});
  }
  else
  {
    // std::cout << "[INSERT_NODE]: NODE ID " << ID <<" ALREADY EXISTS\n";
  }
}

// ███╗░░██╗░█████╗░██████╗░███████╗░██████╗
// ████╗░██║██╔══██╗██╔══██╗██╔════╝██╔════╝
// ██╔██╗██║██║░░██║██║░░██║█████╗░░╚█████╗░
// ██║╚████║██║░░██║██║░░██║██╔══╝░░░╚═══██╗
// ██║░╚███║╚█████╔╝██████╔╝███████╗██████╔╝
// ╚═╝░░╚══╝░╚════╝░╚═════╝░╚══════╝╚═════╝░

//:^(
