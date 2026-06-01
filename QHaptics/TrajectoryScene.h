#ifndef TRAJECTORY_SCENE
#define TRAJECTORY_SCENE

#include "QHaptics/Trajectory.h"

enum TRACE_MODE { INCREMENTAL, BOUND_SPHERE, INTERP_SPHERE };
enum GUIDING_PHASE { NOT, START, GUIDING };
enum ACCURACY_MODE { MANUAL, AUTO, UPDATE };

class TrajectoryScene{
private:
	Trajectory plotting;
	Trajectory toMatch;
	std::vector<Trajectory> prevPlots;

	int currTarget;
	GUIDING_PHASE phase;
	ACCURACY_MODE accMode;
	TRACE_MODE mode;
	HDdouble forceClamp;
	hduVector3Dd forceApplied;
	double proximityBound, rampAmount;
	HLuint effect;
	bool recording;
	bool isTrain;
	bool isFree;
	bool showPlot;
	bool showMatch;
	bool showIndicator;
	int lastPointOfStartGuidance;
	int frameSubInc;
	QString loadedFile;
	GObject startIndicator;

public:
	TrajectoryScene();

	void changeStartIndicator(GObject obj);
	void turnOnOffStartIndicator(bool isOn);

	bool isAccNeedUpdated();
	void signalAccUpdate();
	void accUpdated();
	void setAccMode(bool isAuto);
	ACCURACY_MODE getAccMode();

	void capture(HLcache *cache);
	void initalizeGuidance();
	void setGuidanceForce(HDdouble force[3]);

	void writeCapturedData(char * filename);
	void loadTargetTraj(char * filename);
	void writePrevPathsData(char * filename);
	void displayIndicator(bool isOn);

	void startCapture();
	void stopCapture();
	void setHapticToGraphicWorkspace(hduMatrix h2gt);
	void setTipOffset(hduVector3Dd offset);

	void setFrameRate(int Hz);
	int getFrameRate();

	void pushback_CurrentTraj();
	void clearPrevTraj();
	void drawGraphic();
	void clearPlotTraj();
	void clearMatchTraj();
	void calcForceClamp();
	void changeMode(TRACE_MODE tmode);
	void changeColor(bool plot, float red, float green, float blue);
	void changeIndicatorColor(float red, float green, float blue);
	void changeIndicatorObject();
	void changeIndicatorObject(char* filename);
	void changeIndicatorScaleFactor(double scale);
	int getPassNum();
	void getIndicatorColor(double colorRes[3]);
	void getColor(bool plot, double colorRes[3]);
	void changeWidth(bool plot, double width);
	void changeMagBased(bool plot, bool isOn);
	void changeVisibility(bool plot, bool isOn);
	void setTrainOrCollect(bool isTrain);
	bool isTraining();
	void setFreeformOrGuidance(bool isFree);
	bool isFreeform();

	double calcAccuracy();

	void initializeForceEffect(HLcallbackProc callback);
	void endForceEffect();

protected:
	void incrementalUpdate(HDdouble force[3]);
	void boundSphereUpdate(HDdouble force[3]);
	void interpSphereUpdate(HDdouble force[3]);
	void guideToStart(HDdouble force[3]);
};

#endif