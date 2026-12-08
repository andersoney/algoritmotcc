#ifndef _ROBOT_INTERFACE_H_
#define _ROBOT_INTERFACE_H_

#include <stage.hh>
#include <string>
#include "commonDefs.h"
#include "forcevisualizer.h"

using namespace std;
using namespace Stg;

class RobotInterface
{
public:
    virtual ~RobotInterface() {}

    // Initialize all robot data (pose, connection, velocity, etc.)
    virtual void init(
        int id,
        int numRobots, int numExp, double distant_radius_to_finish,
        string patch,
        double SECURITY_DIST_ENTRANDO, double SECURITY_DIST_SAINDO,
        bool _holo = false,
        double _initialOuterRadius = 21.0) = 0;

    // Implements the main loop of robot
    virtual void walk() = 0;

    // Finish robot, freeing some variables and closing files
    virtual void finish() = 0;

    // Pointers to classes used in Stage
    ModelPosition *pos;
    ModelRanger *laser;
    World *theWorld;

#ifdef DEBUG_FORCES
    ForceVisualizer fv;
#endif
};

int PositionUpdate(Model *pos, RobotInterface *robot);

#endif
