#include "graph_lib.cpp"
/*
  TODO:
  - adaptively update TOP_CONN, WEIGHT_THRESHOLD, INFLATE to work better with given dataset
  - write proof
  - fix supernodes printing out local IDs instead of mapped IDs
*/

int main()
{
  std::string output_file = "graph.txt";
  std::string clusters = "supernodes.txt";
  std::string og = "original_data.txt";
  std::string file = select_dataset();
  
  Graph G = file_to_graph(file, og);

  //store original graph
  graph_to_file(G, output_file);
  
  std::cout << "INITIAL: " << G << std::endl;
  
  double avg_degree = G.edges() / double(G.size());

  //higher for sparse, lower for dense
  //MOVE THIS, LOOK SO UGLY!!!! 
  // INFLATE = 2.0 + 0.5 * std::log10(50.0 / std::max(avg_degree, 1.0));
  // INFLATE = std::clamp(INFLATE, 1.2, 6.0);
  INFLATE = 1.15;
  WEIGHT_THRESHOLD = 1e-5;//std::clamp(WEIGHT_THRESHOLD, 1e-6, 1e-4);
  TOP_CONN = 20;
  //TOP_CONN = std::clamp((int)(2.0 * avg_degree), 500, 1500);

  std::cout << "AVG_DEGREE:       " << avg_degree << "\n";
  std::cout << "INFLATE (r):      " << INFLATE << "\n";
  std::cout << "WEIGHT_THRESHOLD: " << WEIGHT_THRESHOLD << "\n";
  std::cout << "TOP_CONN:         " << TOP_CONN << "\n";

  //timeout backup
  int last_edges = G.edges();  
  int timer = 0;
  std::cout << G << std::endl;
  while (true)
  {
    G.run();
    std::cout << "[MAIN]: iteration " << timer << std::endl;

    print_uptime();

    float change = std::abs(float(G.edges()) - float(last_edges)) / float(last_edges);
    
    if (timer > 5 && change < 0.0005)
    {
      std::cout << "!!!!approximate convergence reached at " << change * 100 << "% change, " << timer <<" iterations!!!!!\n";
      break; 
    }
    
    last_edges = G.edges();
    ++timer;
   
    std::cout << G << std::endl;
  }
  
  std::vector< int > cluster_v;
  
  std::vector< std::pair< int, float > > supernodes = supernode_selector(G);

  for (const auto & [id, weight] : supernodes)
    cluster_v.push_back(id);

  std::cout << "CLUSTER = " << cluster_v.size() << std::endl;

  
  supernodes_to_file(supernodes, clusters);
  
  // combine_supernode_graph(output_file, cluster_v, combined);

  graph_to_file(G, "converged.txt");

  return 0;
}
