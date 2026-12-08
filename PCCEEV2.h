/*
  This file implements PCCEEV2, extending PCCEE with adaptive repulsion during SAINDO.
*/

#ifndef _PCCEEV2_H_
#define _PCCEEV2_H_

#include "PCCEE.h"

struct Vec2
{
	double x, y;
};

/*Implements PCCEEV2 inheriting common robot infrastructure from PCCEE*/
class PCCEEV2 : public PCCEE
{
public:
	// Constructor. pool is the message pool to send and receive msgs
	PCCEEV2(Pool_t *pool);

protected:
	// Alter the values of fx and fy, adding repulsion force (V2 behavior).
	void obstaclesRepulsionForces(double &fx, double &fy) override;

	// Compute attractive force (plus optional normalForce hook).
	void calculeAttractiveForce(double &fx, double &fy, double &norm) override;

private:
	void calculateNormalForce(double &fx, double &fy, double &norm);
	Vec2 rotacionarForca(const Vec2 &forca, double angulo_rad);
};

#endif
