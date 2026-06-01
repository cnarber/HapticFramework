#ifndef TRAJECTORY_H
#define TRAJECTORY_H

#include "QHaptics/TrajPoint.h" //to include all graphics and haptics

class Trajectory{
protected:
	std::vector<TrajPoint> points;
	hduMatrix hapticToGraphicTransform;

	int currIndex;
	double posContrib;
	double springConst;
	double mass;
	int lastMatch;
	double trackingWidth;
	bool magBasedTracking;
	int currStroke;
	hduVector3Dd tipOffset;
	float r,g,b;
	int frameSubInc;
	QString name;
	double posAcc, accelAcc;

public:
	Trajectory();
	Trajectory(Trajectory const& t);
	Trajectory(double posContrib, double springConst, double mass);

	void readFromFile(char*filename);
	void writeToFile(char*filename);
	void writeToFile(std::ofstream* outdata);

	void setHapticToGraphicTransform(hduMatrix h2gt);
	void setTipOffset(hduVector3Dd offset);

	void captureInfo(HLcache *cache, double aVal);
	void drawGraphic();
	void setTrackingWidth(double w);
	void setMagBasedTracking(bool isOn);
	void setColor(float red, float green, float blue);
	void getColor(double colorRes[3]);
	hduVector3Dd calcResForce(int target, hduVector3Dd currPos);

	void setFrameRate(int Hz);
	int getFrameRate();

	QString getName();
	void setName(QString newName);
	void setPosAccuracy(double pos_acc);
	void setAccelAccuracy(double accel_acc);
	double getPosAccuracy();
	double getAccelAccuracy();
	hduVector3Dd getGraphicPosAt(int index);

	void clearPoints();
	void newStroke();

	bool operator==(const Trajectory &other) const;
	bool operator!=(const Trajectory &other) const;

	TrajPoint getPointAt(int index);
	TrajPoint getLastPoint();
	int getSize();

	static char * getOutputTitles();

protected:
	hduVector3Dd calcHGP(int target, hduVector3Dd currPos);
	hduVector3Dd calcHGF();
};

#endif