#ifndef _FINALLOG_H_
#define _FINALLOG_H_

#include <fstream>
#include <string>
#include <iostream>
#include <limits>
#include <math.h>
#include <stage.hh>
#include "commonDefs.h"
using namespace std;

class FinalLog
{
private:
  static FinalLog *INSTANCE;
  static unsigned int num_robots, numFinished;
  static bool initiated;
  static ofstream logFile;
  static unsigned int numTotalIterationsReachGoal; // Total number of iterations
  static unsigned int numTotalIterationsExitGoal;  // Total number of iterations
  static unsigned int numMaxIterationsReachGoal;   // Maximum number of iterations to reach the goal
  static unsigned int numMaxIterationsExitGoal;    // Maximum number of iterations to exit from goal
  static unsigned int numTotalStalls;              // number of times that the robots stalled
  static unsigned int numMsgs;                     // number of messages
  static Stg::usec_t simTime;                      // simulation time in microseconds
  static Stg::usec_t minReachingTargetTime;        // min simulation time in microseconds to reach the target between all robots
  static Stg::usec_t maxReachingTargetTime;        // max simulation time in microseconds to reach the target between all robots
  static double minDistance;                       // minimum distance between robots detected by sensors for all robots
  static double maxVelocity;                       // maximum velocity achieved by any robot
  static double meanDistance, varDistance;         // mean and variance of distance between robots detected by sensors for all robots
  static double meanVelocity, varVelocity;         // mean and variance of velocity achieved by any robot
  static unsigned long nDistance, nVelocity;       // number of mean and variance of distance and velocity entered so far

  static void saveLog();
  static int countLines(const std::string& filename);

  static double prob;

  static string path;

public:
  static void init(string path);

  static void init(double prob);

  static void refresh_not_at_target(unsigned int numIterationsReachGoal,
                                    unsigned int numIterationsExitGoal,
                                    unsigned int numStalls,
                                    Stg::usec_t sim_time,
                                    double maxVel,
                                    double minDist);

  static void refresh(unsigned int numIterationsReachGoal,
                      unsigned int numIterationsExitGoal,
                      unsigned int messages,
                      unsigned int numStalls,
                      Stg::usec_t sim_time,
                      Stg::usec_t reaching_goal_time,
                      double maxVel,
                      double minDist,
                      double meanDist,
                      double varDist,
                      unsigned long ndist,
                      double meanVel,
                      double varVel,
                      unsigned long nveloc);

  static void refresh(unsigned int numIterationsReachGoal,
                      unsigned int numIterationsExitGoal,
                      unsigned int messages,
                      unsigned int numStalls,
                      unsigned long int reachingTargetTime);

  static void finish();
};

#endif
