#include "FinalLog.h"
#include <stdlib.h>
#include <sstream>

// alocating  statics members
unsigned int FinalLog::num_robots, FinalLog::numFinished;
bool FinalLog::initiated;
ofstream FinalLog::logFile;
unsigned int FinalLog::numTotalIterationsReachGoal; // Total number of iterations
unsigned int FinalLog::numTotalIterationsExitGoal;  // Total number of iterations
unsigned int FinalLog::numMaxIterationsReachGoal;   // Maximum number of iterations to reach the goal
unsigned int FinalLog::numMaxIterationsExitGoal;    // Maximum number of iterations to exit from goal
unsigned int FinalLog::numTotalStalls;              // number of times that the robots stalled
FinalLog *FinalLog::INSTANCE;                       // number of messages
unsigned int FinalLog::numMsgs;                     // number of messages
Stg::usec_t FinalLog::simTime;                      // simulation time in microseconds
Stg::usec_t FinalLog::minReachingTargetTime;        // min simulation time in microseconds to reach the target between all robots
Stg::usec_t FinalLog::maxReachingTargetTime;        // max simulation time in microseconds to reach the target between all robots
double FinalLog::minDistance;                       // minimum distance between robots detected by sensors for all robots
double FinalLog::maxVelocity;                       // maximum velocity achieved by any robot
double FinalLog::meanDistance, FinalLog::varDistance; // mean and variance of distance between robots detected by sensors for all robots
double FinalLog::meanVelocity, FinalLog::varVelocity; // mean and variance of velocity achieved by any robot
unsigned long FinalLog::nDistance, FinalLog::nVelocity; // number of mean and variance of distance and velocity entered so far
string FinalLog::path;
double FinalLog::prob;

using namespace std;

void FinalLog::init(string _patch)
{
    if (!initiated)
    {
        numTotalIterationsReachGoal = 0;
        numTotalIterationsExitGoal = 0;
        numMaxIterationsReachGoal = 0;
        numMaxIterationsExitGoal = 0;
        numMsgs = 0;
        numTotalStalls = 0;
        simTime = 0;
        minReachingTargetTime = std::numeric_limits<Stg::usec_t>::max();
        maxReachingTargetTime = 0;
        minDistance = 10000.;
        maxVelocity = 0;
        nDistance = nVelocity = 0;
        varDistance = varVelocity = meanDistance = meanVelocity = 0;
        initiated = true;
        numFinished = 0;
        num_robots = 0;
        path = _patch;
    }
    num_robots++;
}

void FinalLog::init(double p)
{
    if (!initiated)
    {
        numTotalIterationsReachGoal = 0;
        numTotalIterationsExitGoal = 0;
        numMaxIterationsReachGoal = 0;
        numMaxIterationsExitGoal = 0;
        numMsgs = 0;
        numTotalStalls = 0;
        simTime = 0;
        minReachingTargetTime = std::numeric_limits<Stg::usec_t>::max();
        maxReachingTargetTime = 0;
        minDistance = 10000.;
        maxVelocity = 0;
        nDistance = nVelocity = 0;
        varDistance = varVelocity = meanDistance = meanVelocity = 0;
        initiated = true;
        numFinished = 0;
        num_robots = 0;
        prob = p;
    }
    num_robots++;
}

void FinalLog::refresh_not_at_target(unsigned int numIterationsReachGoal,
                                     unsigned int numIterationsExitGoal,
                                     unsigned int numStalls,
                                     Stg::usec_t sim_time,
                                     double maxVel,
                                     double minDist)
{
    numTotalStalls += numStalls;
    numTotalIterationsReachGoal += numIterationsReachGoal;
    numTotalIterationsExitGoal += numIterationsExitGoal;
    if (numIterationsReachGoal > numMaxIterationsReachGoal)
        numMaxIterationsReachGoal = numIterationsReachGoal;
    if (numIterationsExitGoal > numMaxIterationsExitGoal)
        numMaxIterationsExitGoal = numIterationsExitGoal;
    if (sim_time > simTime)
        simTime = sim_time;
    if (maxVelocity < maxVel)
        maxVelocity = maxVel;
    if (minDist < minDistance)
        minDistance = minDist;
}

void FinalLog::refresh(unsigned int numIterationsReachGoal,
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
                       unsigned long nveloc)
{
    numMsgs += messages;
    numTotalStalls += numStalls;
    numTotalIterationsReachGoal += numIterationsReachGoal;
    numTotalIterationsExitGoal += numIterationsExitGoal;

    if (numIterationsReachGoal > numMaxIterationsReachGoal)
        numMaxIterationsReachGoal = numIterationsReachGoal;
    if (numIterationsExitGoal > numMaxIterationsExitGoal)
        numMaxIterationsExitGoal = numIterationsExitGoal;
    if (sim_time > simTime)
        simTime = sim_time;
    if (maxVelocity < maxVel)
        maxVelocity = maxVel;
    if (minDist < minDistance)
        minDistance = minDist;
    if (reaching_goal_time > maxReachingTargetTime)
        maxReachingTargetTime = reaching_goal_time;
    if (reaching_goal_time < minReachingTargetTime)
        minReachingTargetTime = reaching_goal_time;

    if (nDistance + ndist > 0)
    {
        double totalN = (double)(nDistance + ndist);
        varDistance = (nDistance * varDistance + ndist * varDist + ((meanDistance - meanDist) * (meanDistance - meanDist) * nDistance * ndist) / totalN) / totalN;
        meanDistance = (meanDistance * nDistance + meanDist * ndist) / totalN;
        nDistance += ndist;
    }
    if (nVelocity + nveloc > 0)
    {
        double totalN = (double)(nVelocity + nveloc);
        varVelocity = (nVelocity * varVelocity + nveloc * varVel + ((meanVelocity - meanVel) * (meanVelocity - meanVel) * nVelocity * nveloc) / totalN) / totalN;
        meanVelocity = (meanVelocity * nVelocity + meanVel * nveloc) / totalN;
        nVelocity += nveloc;
    }
}

void FinalLog::refresh(unsigned int numIterationsReachGoal,
                       unsigned int numIterationsExitGoal,
                       unsigned int messages,
                       unsigned int numStalls,
                       unsigned long int reachingTargetTime2)
{
    refresh(numIterationsReachGoal, numIterationsExitGoal, messages, numStalls,
            (Stg::usec_t)reachingTargetTime2, (Stg::usec_t)reachingTargetTime2,
            0.0, 10000.0, 0.0, 0.0, 0, 0.0, 0.0, 0);
}

int FinalLog::countLines(const std::string &filename)
{
    std::ifstream file(filename);
    if (!file.is_open())
    {
        LOG_ERROR("Erro ao abrir o arquivo: " << filename);
        return -1;
    }

    int count = 0;
    std::string line;
    while (std::getline(file, line))
    {
        ++count;
    }
    file.close();
    return count;
}

void FinalLog::saveLog()
{
    Stg::usec_t minReachTimeOut = (minReachingTargetTime == std::numeric_limits<Stg::usec_t>::max()) ? 0 : minReachingTargetTime;
    double stdDist = sqrt(varDistance > 0 ? varDistance : 0);
    double stdVel = sqrt(varVelocity > 0 ? varVelocity : 0);

#ifdef USAR_PASTAS
    LOG_INFO("Salvando FinalLog em: " << path);
    logFile.open((path.c_str()));
    logFile << numTotalIterationsReachGoal + numTotalIterationsExitGoal << endl;
    logFile << numMaxIterationsReachGoal + numMaxIterationsExitGoal << endl;
    logFile << numMsgs << endl;
    logFile << numTotalIterationsReachGoal << endl
            << numTotalIterationsExitGoal << endl;
    logFile << numMaxIterationsReachGoal << endl
            << numMaxIterationsExitGoal << endl;
    logFile << numTotalStalls << endl;
    logFile << minReachTimeOut << endl;        // in microseconds
    logFile << maxReachingTargetTime << endl;  // in microseconds
    logFile << simTime << endl;                // in microseconds
    logFile << minDistance << endl;
    logFile << maxVelocity << endl;
    logFile << meanDistance << endl;
    logFile << stdDist << endl;
    logFile << nDistance << endl;
    logFile << meanVelocity << endl;
    logFile << stdVel << endl;
    logFile << nVelocity << endl;
#else
    LOG_INFO("Salvando FinalLog em: " << path);
    if (countLines(path) == 0)
    {
        logFile << "numTotalIterations" << ",";
        logFile << "numMaxIterationsReachGoal + numMaxIterationsExitGoal" << ",";
        logFile << "numMsgs" << ",";
        logFile << "numTotalIterationsReachGoal" << ","
                << "numTotalIterationsExitGoal" << ",";
        logFile << "numMaxIterationsReachGoal" << ","
                << "numMaxIterationsExitGoal" << ",";
        logFile << "numTotalStalls" << ",";
        logFile << "minReachingTargetTime" << ",";
        logFile << "maxReachingTargetTime" << ",";
        logFile << "simTime" << ",";
        logFile << "minDistance" << ",";
        logFile << "maxVelocity" << ",";
        logFile << "meanDistance" << ",";
        logFile << "stdDistance" << ",";
        logFile << "nDistance" << ",";
        logFile << "meanVelocity" << ",";
        logFile << "stdVelocity" << ",";
        logFile << "nVelocity";
    }
    LOG_DEBUG("Linhas no arquivo: " << countLines(path));
    logFile << endl;
    logFile << numTotalIterationsReachGoal + numTotalIterationsExitGoal << ",";
    logFile << numMaxIterationsReachGoal + numMaxIterationsExitGoal << ",";
    logFile << numMsgs << ",";
    logFile << numTotalIterationsReachGoal << ","
            << numTotalIterationsExitGoal << ",";
    logFile << numMaxIterationsReachGoal << ","
            << numMaxIterationsExitGoal << ",";
    logFile << numTotalStalls << ",";
    logFile << minReachTimeOut << ",";
    logFile << maxReachingTargetTime << ",";
    logFile << simTime << ",";
    logFile << minDistance << ",";
    logFile << maxVelocity << ",";
    logFile << meanDistance << ",";
    logFile << stdDist << ",";
    logFile << nDistance << ",";
    logFile << meanVelocity << ",";
    logFile << stdVel << ",";
    logFile << nVelocity;
#endif
    logFile.close();
}

void FinalLog::finish()
{
    numFinished++;
    if (numFinished == num_robots)
    {
        std::ostringstream strs;
        strs << prob;
        std::string probStr = strs.str();

        saveLog();

        exit(0);
    }
}
