#ifndef TRAJ_POINT_H
#define TRAJ_POINT_H

#include "QHaptics/GObject.h" //to include all graphics and haptics

class TrajPoint{
protected:
	hduVector3Dd proxyAccelVec;
	hduVector3Dd proxyPosVec;
	hduQuaternion proxyRotVec;
	int strokeNum;
	double alpha;

public:
	TrajPoint();
	TrajPoint(hduVector3Dd proxyAccelVec, hduVector3Dd proxyPosVec, hduQuaternion proxyRotVec,int sNum, double aVal=1);
	TrajPoint(std::ifstream* input);

	void setData(hduVector3Dd proxyAccelVec, hduVector3Dd proxyPosVec, hduQuaternion proxyRotVec, int sNum);
	void setAccel(hduVector3Dd accel);
	void setPos(hduVector3Dd pos);
	void setRot(hduQuaternion rot);
	void setStroke(int sNum);
	void setData(std::ifstream* input);
	void setAlpha(double val);
	double getAlpha();
	hduVector3Dd getAccel();
	hduVector3Dd getPos();
	hduQuaternion getRot();
	int getStroke();
	void writeData(std::ofstream* output);

	bool operator==(const TrajPoint &other) const;
	bool operator!=(const TrajPoint &other) const;

	static char* getOutputTitles();
};

#endif