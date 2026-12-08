/*
  This file implements a robot without coordination (PCCEE).
  The robot moves to the target using potential field and repels from another robot
  using this method.
*/

#include "PCCEE.h"

// Constructor. pool is the message pool to send and receive msgs
PCCEE::PCCEE(Pool_t *pool) : connection(pool) {}

// Initialize all robot data (pose, connection, velocity, etc.)
void PCCEE::init(int id, int numRobots, int numExp, double distant_radius_to_finish_in, string patch,
                 double _SECURITY_DIST_ENTRANDO, double _SECURITY_DIST_SAINDO, bool _holo,
                 double _initialOuterRadius)
{
    m_id = id;
    m_name = "robot" + intToStr(id);

    Pose pose = pos->GetPose();
    m_x = pose.x;
    m_y = pose.y;
    m_th = pose.a;
    estado = ENTRANDO;
    distant_radius_to_finish = distant_radius_to_finish_in;
    initialOuterRadius = _initialOuterRadius;
    numIterations = numIterationsReachGoal = 0;
    SECURITY_DIST_ENTRANDO = _SECURITY_DIST_ENTRANDO;
    SECURITY_DIST_SAINDO = _SECURITY_DIST_SAINDO;
    holo = _holo;

#ifdef GENERAL_LOG
    log.open(("logs/" + m_name).c_str());
#endif

#ifdef USAR_PASTAS
    std::string h = patch + "/nRobots";
    h += std::to_string(numRobots) + "/logs_";
    h += std::to_string(numExp);
    FinalLog::init(h);
#else
    FinalLog::init(patch + "/logs.csv");
#endif

    init_position_data();

    init_laser();

    finished = false;
    stalls = 0;
    alreadyStalled = false;
    reachingTargetTime = 0;
    minDistance = INFLUENCE;
    maxVelocity = 0;
    mean_distance = INFLUENCE;
    var_distance = 0;
    mean_velocity = 0;
    var_velocity = 0;
    n_distances = 0;
    n_velocities = 0;
}

// Finish robot, freeing some variables and closing files
void PCCEE::finish()
{
#ifdef TELEPORT_ON_FINISH
    Pose p(1000.0, 1000.0, 0.0, 0.0);
    pos->SetPose(p);
    pos->Disable();
#endif
#ifdef GENERAL_LOG
    log.close();
#endif
}

// Alter the values of fx and fy, adding repulsion force.
void PCCEE::obstaclesRepulsionForces(double &fx, double &fy)
{
    double Kobs = Ki; // Weight of the obstacle repulsion forces
    double distance;
    double dx = 0;
    double dy = 0;
    double fx_ = 0, fy_ = 0;
    std::vector<ModelRanger::Sensor> sensors = laser->GetSensors();
    ModelRanger::Sensor sensor = sensors[0];
    const std::vector<meters_t> &scan = sensor.ranges;
    uint32_t sample_count = scan.size();
    double min_distance = 180;
    double influence = INFLUENCE;
    double min_scan = influence;

    for (uint32_t i = 0; i < sample_count; i++)
    {
        distance = scan[i];
        if (min_distance > distance)
        {
            min_distance = distance;
        }
        if (distance < min_scan)
        {
            min_scan = distance;
        }
        if (distance <= influence)
        {
            if (distance < minDistance)
            {
                minDistance = distance;
            }
            dx = distance * cos(m_th + getBearing(i));
            dy = distance * sin(m_th + getBearing(i));
            if (dx < limit && dx >= 0)
                dx = limit;
            if (dx > -limit && dx < 0)
                dx = -limit;
            if (dy < limit && dy >= 0)
                dy = limit;
            if (dy > -limit && dy < 0)
                dy = -limit;
#ifdef mudancas
            double _fx = 0, _fy = 0;
            if (estado == ENTRANDO)
            {
                _fx = -Kobs * CONSTANTE_R * multiplicador_repulsao * (1.0 / distance - 1.0 / (influence * 2)) * (1.0 / pow((double)distance, 2)) * (dx / distance);
                _fy = -Kobs * CONSTANTE_R * multiplicador_repulsao * (1.0 / distance - 1.0 / (influence * 2)) * (1.0 / pow((double)distance, 2)) * (dy / distance);
            }
            else if (estado == SAINDO)
            {
                _fx = -Kobs * (1.0 / distance - 1.0 / (influence * 2)) * (1.0 / pow((double)distance, 2)) * (dx / distance);
                _fy = -Kobs * (1.0 / distance - 1.0 / (influence * 2)) * (1.0 / pow((double)distance, 2)) * (dy / distance);
            }
#else
            double _fx = -Kobs * (1.0 / distance - 1.0 / (influence * 2)) * (1.0 / pow((double)distance, 2)) * (dx / distance);
            double _fy = -Kobs * (1.0 / distance - 1.0 / (influence * 2)) * (1.0 / pow((double)distance, 2)) * (dy / distance);
#endif
            fx += _fx;
            fy += _fy;

            fx_ += _fx;
            fy_ += _fy;
        }
    }
    if (!finished)
    {
        n_distances++;
        iterativeMeanVariance(min_scan, n_distances, &mean_distance, &var_distance);
    }

#ifdef mudancas
    if (estado == ENTRANDO)
    {
        if (min_distance < SECURITY_DIST_ENTRANDO)
        {
            multiplicador_repulsao += 0.1;
        }
        else
        {
            qtd_sem_aumentar_repulsao += 1;
        }
        if (qtd_sem_aumentar_repulsao > 4 && multiplicador_repulsao > 1)
        {
            multiplicador_repulsao -= 0.01;
        }
    }
#endif
#ifdef DEBUG_FORCES
    fv.setRepulsiveForces(fx_, fy_);
#endif
}

void PCCEE::calculeAttractiveForce(double &fx, double &fy, double &norm)
{
#ifdef mudancas
    if (estado == ENTRANDO)
    {
        fx = Ka * fx / norm;
        fy = Ka * fy / norm;
    }
    else if (estado == SAINDO)
    {
        fx = CONSTANTE * Ka * fx / norm;
        fy = CONSTANTE * Ka * fy / norm;
    }
#else
    fx = Ka * fx / norm;
    fy = Ka * fy / norm;
#endif
}

// Implements the main loop of robot.
// Also contain robot controller and
// probabilistic finite state machine codes
void PCCEE::walk()
{
    double fx = 0;
    double fy = 0;
    double norm = 0;
    double angTarget;
    double linAccel;
    double rotAccel;

    numIterations++;

    // how many times robot stall?
    if (pos->Stalled())
    {
        if (!alreadyStalled)
        {
            stalls++;
            alreadyStalled = true;
        }
    }
    else
    {
        alreadyStalled = false;
    }

    Pose pose = pos->GetPose();
    m_x = pose.x;
    m_y = pose.y;
    m_th = pose.a;

    if (pho() < waypointDist && !finished)
    {
        finished = true;
        currentWaypoint = 1 + (rand() % NUMBER_OF_WAYPOINTS);
        estado = SAINDO;
        multiplicador_repulsao = 1;
        pos->SetColor(GOING_OUT_COLOR);

        numIterationsReachGoal = numIterations;
        numIterations = 0;
        reachingTargetTime = theWorld->SimTimeNow();
    }

    if (finished && (distance(m_x, m_y, waypoints[0][0], waypoints[0][1]) >= distant_radius_to_finish))
    {
        FinalLog::refresh(numIterationsReachGoal, numIterations, 0, stalls,
                          theWorld->SimTimeNow(), reachingTargetTime,
                          maxVelocity, minDistance,
                          mean_distance, var_distance, n_distances,
                          mean_velocity, var_velocity, n_velocities);
        FinalLog::finish();
        pos->SetColor(END_COLOR);
        finish();
        finished = false;
    }

#ifdef CHECK_DEAD_ROBOTS
    if (numIterations > DEAD_ITERATIONS)
    {
        FinalLog::refresh_not_at_target(numIterationsReachGoal, numIterations, stalls,
                                        theWorld->SimTimeNow(), maxVelocity, minDistance);
        FinalLog::finish();
        pos->SetColor(END_COLOR);
        finish();
    }
#endif

    destineX = waypoints[currentWaypoint][0];
    destineY = waypoints[currentWaypoint][1];

    fx = (destineX - m_x);
    fy = (destineY - m_y);
    norm = sqrt(pow(fx, 2) + pow(fy, 2));
    calculeAttractiveForce(fx, fy, norm);
#ifdef DEBUG_FORCES
    fv.setAttractiveForces(fx, fy);
#endif

    obstaclesRepulsionForces(fx, fy);

    saturation(fx, fy, maxForce);
#ifdef DEBUG_FORCES
    fv.setResultantForces(fx, fy);
#endif

    if (holo)
    {
        double linAccelX = Kl * (fx * cos(m_th) + fy * sin(m_th)) - Kdp * linSpeed;
        double linAccelY = Kl * (-fx * sin(m_th) + fy * cos(m_th)) - Kdp * linSpeedY;

        linSpeed = linSpeed + linAccelX * (TIME_STEP);
        linSpeedY = linSpeedY + linAccelY * (TIME_STEP);

        this->pos->SetXSpeed(linSpeed);
        this->pos->SetYSpeed(linSpeedY);
        this->pos->SetTurnSpeed(0);
    }
    else
    {
        if (fx == 0 && fy == 0) // Change to inequalities?
            angTarget = m_th;
        else
            angTarget = atan2(fy, fx);

        linAccel = Kl * (fx * cos(m_th) + fy * sin(m_th));
        rotAccel = Kr * (angDiff(angTarget, m_th));

        linAccel += -Kdp * linSpeed;
        rotAccel += -Kdp * rotSpeed;

        linSpeed = linSpeed + linAccel * (TIME_STEP);
        rotSpeed = rotSpeed + rotAccel * (TIME_STEP);

        this->pos->SetXSpeed(linSpeed);
        this->pos->SetTurnSpeed(rotSpeed);
    }

    updateVelocityStatistics();

#ifdef GENERAL_LOG
    log << m_x << " " << m_y << " " << destineX << " " << destineY << " " << endl;
#endif
}

// Calculates mean and variance iteratively.
void PCCEE::iterativeMeanVariance(double x, unsigned long n, double *mean, double *var)
{
    double mean_old = *mean, var_old = *var;
    *mean = mean_old + (x - mean_old) / n;
    *var = var_old + mean_old * mean_old - (*mean) * (*mean) + (x * x - var_old - mean_old * mean_old) / n;
}

// Updates maximum, mean and variance of velocity only if the robot has not finished reaching the target.
void PCCEE::updateVelocityStatistics()
{
    if (!finished)
    {
        Velocity veloc = pos->GetVelocity();
        if (holo)
        {
            double linvec = hypot(veloc.x, veloc.y);
            if (linvec > maxVelocity)
                maxVelocity = linvec;
            n_velocities++;
            iterativeMeanVariance(linvec, n_velocities, &mean_velocity, &var_velocity);
        }
        else
        {
            if (fabs(veloc.x) > maxVelocity)
                maxVelocity = fabs(veloc.x);
            n_velocities++;
            iterativeMeanVariance(veloc.x, n_velocities, &mean_velocity, &var_velocity);
        }
    }
}

// returns the distance between a robot and your goal
double PCCEE::pho()
{
    return hypot(m_x - destineX, m_y - destineY);
}

// Initializes values for sensing with laser, depending on the world file used.
void PCCEE::init_laser()
{
    ModelRanger::Sensor sensor = laser->GetSensors()[0];
    LASER_FOV = rtod(sensor.fov);
    LASER_SAMPLES = sensor.sample_count;
    laser->vis.showArea.set(0);
}

// Used for get the angle of some laser beam on respect to the orientation of robot
double PCCEE::getBearing(int i)
{
    return dtor(-LASER_FOV / 2 + (LASER_FOV / (LASER_SAMPLES - 1)) * i);
}

// Initialize robot position data, i.e. angular and linear velocities,
// initial waypoint to search and seed to random number generator
void PCCEE::init_position_data()
{
    currentWaypoint = 0;
    linSpeed = 0;
    linSpeedY = 0;
    rotSpeed = 0;
    srand(time(NULL) + m_id * 1000);
}

// Convert a integer to string
string PCCEE::intToStr(int integer)
{
    ostringstream stringNumero;
    stringNumero << integer;
    return stringNumero.str();
}

// Saturate a vector to a limit modulo, keeping scale.
void PCCEE::saturation(double &x, double &y, double limit)
{
    double factor;

    if ((x > limit) || (y > limit))
    {
        if (x > y)
        {
            factor = x / limit;
            x = x / factor;
            y = y / factor;
        }
        else
        {
            factor = y / limit;
            y = y / factor;
            x = x / factor;
        }
    }
    if ((x < -limit) || (y < -limit))
    {
        if (x < y)
        {
            factor = x / -limit;
            x = x / factor;
            y = y / factor;
        }
        else
        {
            factor = y / -limit;
            y = y / factor;
            x = x / factor;
        }
    }
}

// Substract two angle values (in radians). The result value lies between
//-2 PI and 2 PI.
double PCCEE::angDiff(double end, double begin)
{
    double returnMe = end - begin;

    if (returnMe > PI)
        returnMe = -(2 * PI - returnMe);
    else if (returnMe < -PI)
        returnMe = 2 * PI + returnMe;

    return returnMe;
}
