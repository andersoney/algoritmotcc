/*
  Creates automatically scenarios for stage.
  This program generates random positions near the goal (X=0,Y=0)
  for a specified number of robots.

  Also it allows specifies the probability to a robot change from WAIT state to IMPATIENT state.
*/

#include <iostream>
#include <fstream>
#include <vector>
#include <cstdlib>
#include <math.h>
#include <string.h>
#include "commonConfig.h"
#include <iostream>
#include <sys/stat.h>
#include <sys/types.h>
#include <errno.h>
#include <stdio.h>
#include "ConfigFile.h"
#include "commonDefs.h"

using namespace std;

typedef struct coord
{
   double x;
   double y;
   double theta;
} coord;

bool intersect(coord newCoord, vector<coord> &history, double mindist)
{
   for (unsigned int i = 0; i < history.size(); i++)
   {
      if (sqrt(pow(newCoord.x - history.at(i).x, 2) + pow(newCoord.y - history.at(i).y, 2)) < mindist)
         return true;
   }
   return false;
}

void rand(coord &newCoord, vector<coord> &history, double minRadius, double maxRadius, double mindist)
{
   double r;
   double pho;
   double theta;

   while (true)
   {
      r = ((double)rand() / ((double)(RAND_MAX) + (double)(1)));
      pho = minRadius + r * (maxRadius - minRadius);
      r = ((double)rand() / ((double)(RAND_MAX) + (double)(1)));
      theta = 0 + r * 2 * M_PI;

      newCoord.x = pho * cos(theta);
      newCoord.y = pho * sin(theta);
      newCoord.theta = atan2(0 - newCoord.y, 0 - newCoord.x);

      newCoord.x = waypoints[0][0] + newCoord.x;
      newCoord.y = waypoints[0][1] + newCoord.y;

      if (!intersect(newCoord, history, mindist))
         break;
   }
}
void outPutDefine(std::ofstream &out, int numRobots, int numExp)
{
   std::string s = "saidas/nRobots";
   s += std::to_string(numRobots);
   int status = mkdir(s.c_str(), 0755);
   if (status == 0)
   {
      LOG_DEBUG("Pasta criada: " << s);
   }
   else if (errno == EEXIST)
   {
      LOG_DEBUG("Pasta já existe: " << s);
   }
   else
   {
      LOG_ERROR("Erro ao criar pasta: " << strerror(errno));
   }
   out.open("saidas/saida_" + std::to_string(numRobots) + "_" + std::to_string(numExp) + ".log");
   if (!out.is_open())
   {
      exit(15);
   }
   else
   {
   }
   LOG_DEBUG("Finalizando outputDefine");
   cout.rdbuf(out.rdbuf());
   LOG_DEBUG("Finalizando outputDefine");
}

double calcularRaio(int N, double d)
{
   const double densidade = 1.5; // Constante de empacotamento hexagonal aproximada
   return d * std::sqrt(N / densidade);
}

int main(int argc, char **argv)
{
   LOG_INFO("Criando cenário");
   std::ofstream out;
   double D, SECURITY_DIST_ENTRANDO, SECURITY_DIST_SAINDO;
   vector<coord> history;
   coord tmp;

   LOG_DEBUG("argumentos: " << argc);
   if (argc < 3)
   {
      LOG_ERROR("Invalid parameters");
      LOG_ERROR("Use: createScenario <file> <numRobots> <num_exp> [video/patch] [holo] [PCCEE|PCCEEV2]");
      exit(1);
   }
   ConfigFile cf("config.ini");
   try
   {
      D = atof(cf.valueOf("D").c_str());
      SECURITY_DIST_ENTRANDO = atof(cf.valueOf("SECURITY_DIST_ENTRANDO").c_str());
      SECURITY_DIST_SAINDO = atof(cf.valueOf("SECURITY_DIST_SAINDO").c_str());
   }
   catch (string str)
   {
      LOG_ERROR("Configuration file is incorrect: " << str);
      exit(1);
   }
   LOG_DEBUG("SECURITY_DIST (entrando:saindo) = " << SECURITY_DIST_ENTRANDO << ":" << SECURITY_DIST_SAINDO);

   int numExp = atoi(argv[3]);
   string patch = "saidas";
   int holo = 0;
   string algorithm = "PCCEEV2";
   bool isVideo = false;
   for (int argi = 4; argi < argc; argi++)
   {
      if (strcmp(argv[argi], "video") == 0)
      {
         isVideo = true;
      }
      else if (strcmp(argv[argi], "1") == 0 || strcmp(argv[argi], "holo") == 0 || strcmp(argv[argi], "true") == 0)
      {
         holo = 1;
      }
      else if (strcmp(argv[argi], "0") == 0 || strcmp(argv[argi], "diff") == 0 || strcmp(argv[argi], "false") == 0)
      {
         holo = 0;
      }
      else if (strcasecmp(argv[argi], "PCCEE") == 0)
      {
         algorithm = "PCCEE";
      }
      else if (strcasecmp(argv[argi], "PCCEEV2") == 0)
      {
         algorithm = "PCCEEV2";
      }
      else
      {
         patch = argv[argi];
      }
   }
   LOG_INFO("Pasta: " << patch << " | Holonomico: " << holo << " | Algoritmo: " << algorithm);

   LOG_DEBUG("Startando definicoes basicas.");

   int numRobots = atoi(argv[2]);
   double raio = calcularRaio(numRobots, 1.5);
   LOG_INFO("Raio: " << raio << " | Number exp: " << numExp << " | Number Robot: " << numRobots);
   int numRobot = 0;

   srand(time(NULL) + numExp * 1000 + numRobots);
   ofstream output((string(argv[1]) + ".world").c_str());

   output << "# defines 'map' object used for floorplans" << endl
          << "include \"map.inc\"" << endl
          << endl

          << "# defines sick laser" << endl
          << "include \"sick.inc\"" << endl
          << endl
          << "# defines Pioneer-like robots" << endl
          << "include \"pioneer.inc\"" << endl
          << endl
          << "# set the resolution of the underlying raytrace model in meters" << endl
          << "resolution 0.1" << endl
          << "" << endl
          << "speedup -1" << endl
          << "" << endl
          << "# configure the GUI window" << endl
          << "window" << endl
          << "( " << endl
          << "  size [ 591.000 638.000 ] " << endl
          << "  center [ " << waypoints[0][0] << " " << waypoints[0][1] << " ] " << endl
          << "  show_data 1" << endl;

   if (isVideo)
   {
      output << "  screenshots 1" << endl;
   }

   output << ")" << endl
          << "define robot pioneer2dx" << endl
          << "(" << endl
          << "sicklaser ()" << endl
          << "size [0.44 0.44 0.44]" << endl
          << "localization \"gps\"" << endl
          << "localization_origin [ 0 0 0 0 ]" << endl;
   if (holo)
   {
      output << "drive \"omni\"" << endl;
   }
   output << ")" << endl
          << endl;

   for (int i = 0; i < numRobots; i++)
   {
      LOG_TRACE("Criando robô: " << i);
      rand(tmp, history, D, D + 8., 1);

      history.push_back(tmp);

      output << "robot" << endl
             << "(" << endl
             << "  name \"robot" << numRobot << "\"" << endl
             << "  color \"red\"" << endl
             << "  pose [" << tmp.x << " " << tmp.y << " 0 " << (180 / 3.1416) * tmp.theta << "]" << endl
             << "  ctrl \"coordination.so " << i << " " << numRobots << " " << numExp << " " << raio << " " << patch << " "
             << SECURITY_DIST_ENTRANDO << " " << SECURITY_DIST_SAINDO << " " << holo << " " << algorithm << " " << (D + 8.0) << "\"" << endl
             << ")" << endl
             << endl;

      numRobot++;
   }

   output.close();
}
