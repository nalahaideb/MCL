#ifndef CONSTANT_H
#define CONSTANT_H
#include <iostream>
#include <vector>
#include <algorithm>
#include <string>
#include <fstream>
#include <unordered_map>
#include <cmath>
#include <ctime>
#include <unistd.h>

static double WEIGHT_THRESHOLD = 0.0001;
static double INFLATE = 2.0;
static int TOP_CONN = 50;

const std::string dir_string = "/home/vizor/Desktop/ciss358_datasets/";
const std::string test_string= "/home/vizor/Desktop/algorithms/p/code/synthetic_graphs/";

//constants for existing (STANDALONE) datasets
std::string spotify_dir = "spotify_database";
std::string fb_mini     = "fb_ntwk_mini.txt";
std::string facebook    = "fb_ntwk.txt";
std::string DBLP_auth   = "large_datasets/coauth-DBLP-proj-graph/coauth-DBLP-proj-graph.txt";
std::string stack_o     = "threads-stack-overflow-proj-graph/threads-stack-overflow-proj-graph.txt";
std::string gowalla     = "loc_gowalla.txt";

//synthetic data sets (shit)
std::string synth_small = "dl_5k_30k.txt";
std::string synth_med   = "dl_10k_80k.txt";
std::string synth_large = "dl_100k_500k.txt";

std::vector< std::string > datasets =
  {fb_mini, facebook, DBLP_auth, gowalla, stack_o};

std::vector< std::string > syndata =
  {synth_small, synth_med, synth_large};
#endif
