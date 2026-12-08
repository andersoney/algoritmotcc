/*
  This file implements PCCEEV2, extending PCCEE with adaptive repulsion during SAINDO.
*/

#include "PCCEEV2.h"

// Constructor. pool is the message pool to send and receive msgs
PCCEEV2::PCCEEV2(Pool_t *pool) : PCCEE(pool)
{
}

// Alter the values of fx and fy, adding repulsion force (V2 behavior).
void PCCEEV2::obstaclesRepulsionForces(double &fx, double &fy)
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
            double _fx = 0, _fy = 0;
            if (estado == ENTRANDO)
            {
                _fx = -Kobs * CONSTANTE_R * multiplicador_repulsao * (1.0 / distance - 1.0 / (influence * 2)) * (1.0 / pow((double)distance, 2)) * (dx / distance);
                _fy = -Kobs * CONSTANTE_R * multiplicador_repulsao * (1.0 / distance - 1.0 / (influence * 2)) * (1.0 / pow((double)distance, 2)) * (dy / distance);
            }
            else if (estado == SAINDO)
            {
                _fx = -Kobs * multiplicador_repulsao * (1.0 / distance - 1.0 / (influence * 2)) * (1.0 / pow((double)distance, 2)) * (dx / distance);
                _fy = -Kobs * multiplicador_repulsao * (1.0 / distance - 1.0 / (influence * 2)) * (1.0 / pow((double)distance, 2)) * (dy / distance);
            }
            fx_ += _fx;
            fy_ += _fy;
        }
    }

    double repulsionScale = 1.0;
    if (estado == ENTRANDO)
    {
        double distToTarget = distance(m_x, m_y, waypoints[0][0], waypoints[0][1]);
        if (distToTarget > initialOuterRadius)
        {
            double excess = distToTarget - initialOuterRadius;
            repulsionScale = 1.0 - (excess / repulsionDecayDist);
            if (repulsionScale < 0.0)
                repulsionScale = 0.0;
        }
    }
    fx += fx_ * repulsionScale;
    fy += fy_ * repulsionScale;
    if (!finished)
    {
        n_distances++;
        iterativeMeanVariance(min_scan, n_distances, &mean_distance, &var_distance);
    }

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
    if (estado == SAINDO)
    {
        if (min_distance < SECURITY_DIST_SAINDO)
        {
            multiplicador_repulsao += 0.1;
        }
        else if (multiplicador_repulsao > 1)
        {
            multiplicador_repulsao -= 0.05;
        }
    }
#ifdef DEBUG_FORCES
    fv.setRepulsiveForces(fx_ * repulsionScale, fy_ * repulsionScale);
#endif
}

void PCCEEV2::calculeAttractiveForce(double &fx, double &fy, double &norm)
{
    PCCEE::calculeAttractiveForce(fx, fy, norm);
#ifdef normalForce
    calculateNormalForce(fx, fy, norm);
#endif
}

Vec2 PCCEEV2::rotacionarForca(const Vec2 &forca, double angulo_rad)
{
    double cos_a = std::cos(angulo_rad);
    double sin_a = std::sin(angulo_rad);

    return {
        forca.x * cos_a - forca.y * sin_a,
        forca.x * sin_a + forca.y * cos_a};
}

void PCCEEV2::calculateNormalForce(double &fx, double &fy, double &norm)
{
    bool horario = true;
    Vec2 p1 = {100, 100};
    Vec2 p2 = {-999999, 100};
    Vec2 forca_local;

    double dx = p2.x - p1.x;
    double dy = p2.y - p1.y;

    // 2. Vetor normal à reta (90°)
    double nx = horario ? dy : -dy;
    double ny = horario ? -dx : dx;
    // 3. Normaliza
    double len = std::sqrt(nx * nx + ny * ny);
    if (len == 0)
        forca_local = {0, 0};

    nx /= len;
    ny /= len;
    cout << "Normal unitária: " << nx << " - " << ny << endl;

    // 4. Aplica magnitude proporcional à distância
    nx *= norm;
    ny *= norm;

    // 5. Transforma a força para o referencial local do robô
    Pose pose = pos->GetPose();
    double cos_r = std::cos(-pose.a); // rotação inversa para referencial do robô
    double sin_r = std::sin(-pose.a);

    forca_local.x = nx * cos_r - ny * sin_r;
    forca_local.y = nx * sin_r + ny * cos_r;
    cout << "Normal unitária: (" << forca_local.x << ", " << forca_local.y << ")" << m_x - 100 << "," << m_y - 100 << " - " << m_th << endl;
#ifdef SHOW_NORMAL_OUTPUT_FORCE
    fv.setNormalOutputForce(forca_local.x, forca_local.y);
#endif
}
