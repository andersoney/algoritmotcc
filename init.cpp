#include "RobotInterface.h"
#include "PCCEEV2.h"
#include "PCCEE.h"
#include <iostream>
#include <algorithm>
#include <cctype>

using namespace std;
using namespace Stg;

Pool_t pool;

int PositionUpdate(Model *pos, RobotInterface *robot)
{
    robot->walk();
    return 0;
}

// String tokenizer. From http://oopweb.com/CPP/Documents/CPPHOWTO/Volume/C++Programming-HOWTO-7.html
void Tokenize(const string &str,
              vector<string> &tokens,
              const string &delimiters = " ")
{
    // Skip delimiters at beginning.
    string::size_type lastPos = str.find_first_not_of(delimiters, 0);
    // Find first "non-delimiter".
    string::size_type pos = str.find_first_of(delimiters, lastPos);

    while (string::npos != pos || string::npos != lastPos)
    {
        // Found a token, add it to the vector.
        tokens.push_back(str.substr(lastPos, pos - lastPos));
        // Skip delimiters.  Note the "not_of"
        lastPos = str.find_first_not_of(delimiters, pos);
        // Find next "non-delimiter"
        pos = str.find_first_of(delimiters, lastPos);
    }
}

extern "C" int Init(Model *mod, CtrlArgs *args)
{
    vector<string> tokens;
    Tokenize(args->worldfile, tokens);

    string algorithm = (tokens.size() > 9) ? tokens[9] : "PCCEEV2";
    string algUpper = algorithm;
    std::transform(algUpper.begin(), algUpper.end(), algUpper.begin(),
                   [](unsigned char c) { return std::toupper(c); });

    RobotInterface *robot = nullptr;
    if (algUpper == "PCCEE")
    {
        robot = new PCCEE(&pool);
    }
    else
    {
        robot = new PCCEEV2(&pool);
    }

    robot->pos = (ModelPosition *)mod;
    robot->pos->AddCallback(Model::CB_UPDATE, (model_callback_t)PositionUpdate, robot);
    robot->laser = (ModelRanger *)mod->GetChild("ranger:1");
    robot->theWorld = mod->GetWorld();
    robot->laser->Subscribe(); // starts the laser updates
    robot->pos->Subscribe();   // starts the position updates
    bool holo = (tokens.size() > 8) ? (atoi(tokens[8].c_str()) != 0) : false;
    double initialOuterRadius = (tokens.size() > 10) ? atof(tokens[10].c_str()) : 21.0;
    robot->init(atoi(tokens[1].c_str()), atoi(tokens[2].c_str()),
                atoi(tokens[3].c_str()), atof(tokens[4].c_str()),
                tokens[5],
                atof(tokens[6].c_str()), atof(tokens[7].c_str()),
                holo, initialOuterRadius);
#ifdef DEBUG_FORCES
    robot->pos->AddVisualizer(&robot->fv, true);
#endif
    return 0;
}
