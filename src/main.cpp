#include "mcl.h"
#include <cstdlib>
#include <filesystem>
/*
  TODO:
  - adaptively update TOP_CONN, WEIGHT_THRESHOLD, INFLATE to work better with given dataset
  - write proof
*/

static void usage(const char * prog)
{
  std::cout <<
    "usage: " << prog << " <edge_list> [options]\n"
    "\n"
    "  <edge_list>   one edge per line: \"from to [weight]\" (space or tab separated,\n"
    "                '#' / '%' comment lines ignored, weight defaults to 1.0)\n"
    "\n"
    "options:\n"
    "  -r <float>    inflation exponent            (default " << INFLATE << ")\n"
    "  -t <float>    prune weights below this      (default " << WEIGHT_THRESHOLD << ")\n"
    "  -k <int>      keep top-k edges per node     (default " << TOP_CONN << ")\n"
    "  -o <dir>      output directory              (default out)\n"
    "  -h            show this help\n";
}

int main(int argc, char ** argv)
{
  std::string file;
  std::string out_dir = "out";

  for (int i = 1; i < argc; ++i)
  {
    std::string arg = argv[i];
    auto need_value = [&]() -> std::string
    {
      if (i + 1 >= argc)
      {
        std::cerr << "missing value for " << arg << "\n";
        std::exit(2);
      }
      return argv[++i];
    };

    try
    {
      if (arg == "-h" || arg == "--help") { usage(argv[0]); return 0; }
      else if (arg == "-r") INFLATE = std::stod(need_value());
      else if (arg == "-t") WEIGHT_THRESHOLD = std::stod(need_value());
      else if (arg == "-k") TOP_CONN = std::stoi(need_value());
      else if (arg == "-o") out_dir = need_value();
      else if (!arg.empty() && arg[0] == '-') { std::cerr << "unknown option " << arg << "\n\n"; usage(argv[0]); return 2; }
      else if (file.empty()) file = arg;
      else { std::cerr << "unexpected argument " << arg << "\n\n"; usage(argv[0]); return 2; }
    }
    catch (const std::exception &)
    {
      std::cerr << "invalid value for " << arg << "\n";
      return 2;
    }
  }

  if (file.empty()) { usage(argv[0]); return 2; }
  if (INFLATE <= 1.0 || WEIGHT_THRESHOLD < 0 || TOP_CONN < 1)
  {
    std::cerr << "need -r > 1, -t >= 0, -k >= 1\n";
    return 2;
  }

  std::filesystem::create_directories(out_dir);
  const std::string clusters  = (std::filesystem::path(out_dir) / "supernodes.txt").string();
  const std::string converged = (std::filesystem::path(out_dir) / "converged.txt").string();

  //file_to_graph already printed the reason on failure
  Graph G = [&]() -> Graph
  {
    try { return file_to_graph(file); }
    catch (const Exception &) { std::exit(1); }
  }();

  std::cout << "INITIAL: " << G << std::endl;

  double avg_degree = G.edges() / double(G.size());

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

  std::vector< std::pair< int, float > > supernodes = supernode_selector(G);

  std::cout << "CLUSTER = " << supernodes.size() << std::endl;

  supernodes_to_file(supernodes, clusters);
  graph_to_file(G, converged);

  std::cout << "[MAIN]: wrote " << clusters << " and " << converged << std::endl;
  return 0;
}
