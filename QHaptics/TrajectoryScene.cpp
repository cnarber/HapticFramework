#include "QHaptics/TrajectoryScene.h"

TrajectoryScene::TrajectoryScene(){
	currTarget = -1;
	effect = 0;
	phase = GUIDING_PHASE::NOT;
	mode = TRACE_MODE::INCREMENTAL;
	proximityBound = 4; //4 mm
	rampAmount = 0.0005;
	recording = false;
	isTrain = true;
	lastPointOfStartGuidance=0;
	isFree = false;
	plotting.setColor(1,0,0.5f);
	toMatch.setColor(0,1,0);
	showMatch=showPlot=true;
	plotting.setTrackingWidth(0.75);
	frameSubInc = 16;
	showIndicator = false;
	accMode = ACCURACY_MODE::MANUAL;
}

bool TrajectoryScene::isAccNeedUpdated(){return accMode==ACCURACY_MODE::UPDATE;}
void TrajectoryScene::signalAccUpdate(){accMode=ACCURACY_MODE::UPDATE;}
void TrajectoryScene::accUpdated(){accMode=ACCURACY_MODE::AUTO;}
ACCURACY_MODE TrajectoryScene::getAccMode(){return accMode;}
void TrajectoryScene::setAccMode(bool isAuto){
	if(isAuto) accMode=ACCURACY_MODE::AUTO;
	else accMode=ACCURACY_MODE::MANUAL;
}

void TrajectoryScene::setHapticToGraphicWorkspace(hduMatrix h2gt){
	plotting.setHapticToGraphicTransform(h2gt);
	toMatch.setHapticToGraphicTransform(h2gt);
}
void TrajectoryScene::setTipOffset(hduVector3Dd offset){
	plotting.setTipOffset(offset);
}

void TrajectoryScene::changeStartIndicator(GObject obj){
	startIndicator = obj;
}

void TrajectoryScene::turnOnOffStartIndicator(bool isOn){
	startIndicator.setVisibility(isOn);
}

void TrajectoryScene::writePrevPathsData(char * filename){
	std::ofstream outdata;
	outdata.open(filename);
	// file couldn't be opened
	if(!outdata) {return;}
	outdata << loadedFile.toAscii().data() << "\n";
	for(std::vector<Trajectory>::iterator it=prevPlots.begin(); it !=prevPlots.end(); it++){
		outdata << it->getPosAccuracy() << " ";
	}
	outdata << "\n";
	for(std::vector<Trajectory>::iterator it=prevPlots.begin(); it !=prevPlots.end(); it++){
		outdata << it->getAccelAccuracy() << " ";
	}
	outdata << "\n";
	outdata << Trajectory::getOutputTitles() << "\n";
	for(std::vector<Trajectory>::iterator it=prevPlots.begin(); it !=prevPlots.end(); it++){
		outdata << "%" << it->getName().toAscii().data() << "%\n";
		it->writeToFile(&outdata);
	}
	outdata.close();
}

void TrajectoryScene::setFrameRate(int Hz){
	plotting.setFrameRate(Hz);
	toMatch.setFrameRate(Hz);
	frameSubInc = (int)(1000/(double)Hz);
}
int TrajectoryScene::getFrameRate(){return (int)(100/(double)frameSubInc);}

void TrajectoryScene::startCapture(){
	lastPointOfStartGuidance=0;
	recording=true;
	plotting.newStroke();
}
void TrajectoryScene::stopCapture(){recording=false;}

void TrajectoryScene::capture(HLcache *cache){
	if(recording)
		this->plotting.captureInfo(cache, 1);
	if(phase == GUIDING_PHASE::START && isTrain && !isFree)
		this->plotting.captureInfo(cache, 0);
}

void TrajectoryScene::pushback_CurrentTraj(){
	if(plotting.getSize()==0) return;
	for(std::vector<Trajectory>::iterator it = prevPlots.begin(); it != prevPlots.end(); it++)
		if(*it == plotting) return;
	Trajectory newPlot = Trajectory(plotting); 
	newPlot.setName("Pass #"+QString::number(prevPlots.size()+1));
	prevPlots.push_back(newPlot);
}
int TrajectoryScene::getPassNum(){
	return prevPlots.size()+1;
}

void TrajectoryScene::clearPrevTraj(){
	prevPlots.clear();
}

void TrajectoryScene::clearPlotTraj(){plotting.clearPoints();}
void TrajectoryScene::clearMatchTraj(){toMatch.clearPoints();}
void TrajectoryScene::changeMode(TRACE_MODE tmode){mode=tmode;}

void TrajectoryScene::initalizeGuidance(){
	if(toMatch.getSize() == 0) return;
	recording = false;
	plotting.clearPoints();
	forceApplied.set(0,0,0);
	currTarget = 0;
	phase = GUIDING_PHASE::START;
	startIndicator.setTransform(hduMatrix::createTranslation(toMatch.getGraphicPosAt(0)));	
}

void TrajectoryScene::writeCapturedData(char * filename){this->plotting.writeToFile(filename);}
void TrajectoryScene::loadTargetTraj(char * filename){
	loadedFile = filename;
	phase = GUIDING_PHASE::NOT;
	forceApplied.set(0,0,0);
	currTarget = -1;
	this->toMatch.readFromFile(filename);
	plotting.clearPoints();
	startIndicator.setTransform(hduMatrix::createTranslation(toMatch.getGraphicPosAt(0)));
}

void TrajectoryScene::drawGraphic(){
	if(showMatch)
		this->toMatch.drawGraphic();
	glTranslated(0,.05,0); //used to alliviate fighting
	if(showPlot)
		this->plotting.drawGraphic();
	
	if(showMatch){
		if(startIndicator.isInitialized()){
			if(phase == GUIDING_PHASE::START || showIndicator){
				startIndicator.drawGraphic();
				startIndicator.rotate(1,0,1,0);
			}
		}
		else{startIndicator.constructStarDList();}
	}
	
}
void TrajectoryScene::calcForceClamp(){
	hdGetDoublev(HD_NOMINAL_MAX_CONTINUOUS_FORCE, &forceClamp);
}
//Guidance Functions

void TrajectoryScene::setGuidanceForce(HDdouble force[3]){
	if(!phase) return;
	if(phase == GUIDING_PHASE::START)
		guideToStart(force);
	else {
		if(mode == TRACE_MODE::INCREMENTAL)
			incrementalUpdate(force);
		else if(mode == TRACE_MODE::BOUND_SPHERE)
			boundSphereUpdate(force);
		else if(mode == TRACE_MODE::INTERP_SPHERE)
			interpSphereUpdate(force);
	}
}

void TrajectoryScene::incrementalUpdate(HDdouble force[3]){
	if(plotting.getSize()-lastPointOfStartGuidance==toMatch.getSize()){
		phase = GUIDING_PHASE::NOT;
		forceApplied.set(0,0,0);
		currTarget = -1;
		recording = false;
		if(accMode==ACCURACY_MODE::AUTO) accMode=ACCURACY_MODE::UPDATE;
		return;
	}
	forceApplied = toMatch.calcResForce(plotting.getSize()-lastPointOfStartGuidance,plotting.getLastPoint().getPos());
	HDdouble forceMag = hduVecMagnitude(forceApplied);
	if(forceMag > forceClamp){
		hduVecNormalizeInPlace(forceApplied);
		hduVecScaleInPlace(forceApplied, forceClamp);
	}
	force[0]=forceApplied[0];
	force[1]=forceApplied[1];
	force[2]=forceApplied[2];
}
void TrajectoryScene::boundSphereUpdate(HDdouble force[3]){}
void TrajectoryScene::interpSphereUpdate(HDdouble force[3]){}

void TrajectoryScene::guideToStart(HDdouble force[3]){
	hduVector3Dd dist;
	if(plotting.getSize()==0) return;
	hduVecSubtract(dist, toMatch.getPointAt(0).getPos(), plotting.getLastPoint().getPos());
	HDdouble distMag = hduVecMagnitude(dist);
	if(distMag<proximityBound){
		force[0]=force[1]=force[2]=0;
		recording = true;
		lastPointOfStartGuidance = plotting.getSize();
		plotting.newStroke();
		phase = GUIDING_PHASE::GUIDING;
		return;
	}
	hduVecNormalizeInPlace(dist);
	hduVecScaleInPlace(dist, rampAmount);

	hduVecAdd(forceApplied, forceApplied, dist);
	HDdouble forceMag = hduVecMagnitude(forceApplied);
	if(forceMag > forceClamp){
		hduVecNormalizeInPlace(forceApplied);
		hduVecScaleInPlace(forceApplied, forceClamp);
	}	

	force[0]=forceApplied[0];
	force[1]=forceApplied[1];
	force[2]=forceApplied[2];
}

void TrajectoryScene::initializeForceEffect(HLcallbackProc callback){
	effect = hlGenEffects(1);

	hlBeginFrame();
	hlCallback(HL_EFFECT_COMPUTE_FORCE, callback, (void*)this);
	hlStartEffect(HL_EFFECT_CALLBACK, effect);
	hlEndFrame();
}


void TrajectoryScene::changeIndicatorColor(float red, float green, float blue){
	this->startIndicator.changeColor(red,green,blue);
}
void TrajectoryScene::changeColor(bool plot, float red, float green, float blue){
	if(plot){
		plotting.setColor(red,green,blue);
	} else {
		toMatch.setColor(red,green,blue);
	}
}
void TrajectoryScene::changeWidth(bool plot, double width){
	if(plot){
		plotting.setTrackingWidth(width);
	} else {
		toMatch.setTrackingWidth(width);
	}
}
void TrajectoryScene::changeMagBased(bool plot, bool isOn){
	if(plot){
		plotting.setMagBasedTracking(isOn);
	} else {
		toMatch.setMagBasedTracking(isOn);
	}
}
void TrajectoryScene::changeVisibility(bool plot, bool isOn){
	if(plot){
		showPlot = isOn;
	} else {
		showMatch = isOn;
	}
}
void TrajectoryScene::getIndicatorColor(double colorRes[3]){
	startIndicator.getColor(colorRes);
}
void TrajectoryScene::getColor(bool plot, double colorRes[3]){
	if(plot){
		plotting.getColor(colorRes);
	} else {
		toMatch.getColor(colorRes);
	}
}

void TrajectoryScene::setTrainOrCollect(bool isTrain){
	if(isTrain != this->isTrain){
		recording = false;
		phase = GUIDING_PHASE::NOT;
		this->isTrain = isTrain;
	}
}
void TrajectoryScene::setFreeformOrGuidance(bool isFree){
	if(isFree != this->isFree){
		recording = false;
		phase = GUIDING_PHASE::NOT;
		this->isFree = isFree;
	}
}

bool TrajectoryScene::isTraining(){return isTrain;}
bool TrajectoryScene::isFreeform(){return isFree;}

void TrajectoryScene::endForceEffect(){
	if(effect){
		hlBeginFrame();
		hlStopEffect(effect);
		hlEndFrame();

		hlDeleteEffects(effect, 1);
	}
}

//Longest Common Duplicate Subsequence
double TrajectoryScene::calcAccuracy(){
	if(recording || phase != GUIDING_PHASE::NOT) return 0;
	if(toMatch.getSize()==0 || plotting.getSize()==0) return 0;

	std::vector<int> lcv;
	
	int plottingSize = (int)ceil(plotting.getSize()/(double)frameSubInc);
	int toMatchSize = (int)ceil(toMatch.getSize()/(double)frameSubInc);

	for(int i=0; i<plottingSize*2; i++)
		lcv.push_back(0);

	for(int i=0; i<toMatch.getSize(); i+=frameSubInc){	//Xi
		for(int j=0; j<plotting.getSize(); j+=frameSubInc){ //Yj
			//First calculate distance between two points.
			double dist = plotting.getPointAt(j).getPos().distanceSqr(toMatch.getPointAt(i).getPos());
			//strokes do not match...do not count even if close in proximity
			//used sqrt so val is positive...if less than proximityBound then it is a hit...otherwise find longest prior to this point
			if(plotting.getPointAt(j).getStroke()==toMatch.getPointAt(i).getStroke() && dist < proximityBound){
				int iindex = ((i/frameSubInc) % 2) * plottingSize;
				if(j==0) lcv[iindex] = 1; //case 0: one point in plotting.
				else lcv[iindex + j/frameSubInc] = lcv[iindex + j/frameSubInc-1] + 1; //case 1: point matches, align previous points
			} else {
				int iindex = ((i/frameSubInc) % 2) * plottingSize;
				int iindexm1 = ((i/frameSubInc-1) % 2) * plottingSize;
				if(j==0 && i==0) lcv[0] = 0;
				else if(j==0) lcv[iindex] = lcv[iindexm1];
				else if(i==0) lcv[j/frameSubInc] = lcv[j/frameSubInc-1];
				else lcv[iindex+j/frameSubInc] = max(lcv[iindexm1+j/frameSubInc],lcv[iindex+j/frameSubInc-1]);
			}
		}
	}
	int iindex = ((toMatchSize-1) % 2 + 1) * plottingSize-1;
//    Free2DArray(lcv);
	double acc = ((double)lcv[iindex])/plottingSize;
	lcv.clear();

	////////////////////////////////////////////////////
	//Symmetric Comparision
	////////////////////////////////////////////////////

	for(int i=0; i<toMatchSize*2; i++)
		lcv.push_back(0);

	for(int i=0; i<plotting.getSize(); i+=frameSubInc){	//Xi
		for(int j=0; j<toMatch.getSize(); j+=frameSubInc){ //Yj
			//First calculate distance between two points.
			double dist = plotting.getPointAt(i).getPos().distanceSqr(toMatch.getPointAt(j).getPos());
			//used sqrt so val is positive...if less than proximityBound then it is a hit...otherwise find longest prior to this point
			if(plotting.getPointAt(i).getStroke()==toMatch.getPointAt(j).getStroke() && dist < proximityBound){
				int iindex = (i/frameSubInc % 2) * toMatchSize;
				if(j==0) lcv[iindex] = 1; //case 0: one point in plotting.
				else lcv[iindex + j/frameSubInc] = lcv[iindex + j/frameSubInc-1] + 1; //case 1: point matches, align previous points
			} else {
				int iindex = (i/frameSubInc % 2) * toMatchSize;
				int iindexm1 = ((i/frameSubInc-1) % 2) * toMatchSize;
				if(j==0 && i==0) lcv[0] = 0;
				else if(j==0) lcv[iindex] = lcv[iindexm1];
				else if(i==0) lcv[j/frameSubInc] = lcv[j/frameSubInc-1];
				else lcv[iindex+j/frameSubInc] = max(lcv[iindexm1+j/frameSubInc],lcv[iindex+j/frameSubInc-1]);
			}
		}
	}
	iindex = ((plottingSize-1) % 2 + 1) * toMatchSize-1;

	double acc2 = ((double)lcv[iindex])/toMatchSize;

	lcv.clear();

	double posAcc = min(acc,acc2);

	plotting.setPosAccuracy(posAcc);

	return posAcc;
}

void TrajectoryScene::changeIndicatorObject(){
	//load model
	startIndicator = GObject(startIndicator,true);
}
void TrajectoryScene::changeIndicatorObject(char* filename){
	//load model
	GLMmodel* model = glmReadOBJ(filename);
	if(model==0) return;
	glmUnitize(model);
	startIndicator = GObject(startIndicator, model);
}
void TrajectoryScene::changeIndicatorScaleFactor(double scale){
	startIndicator.setScaleFactor(scale);
}

void TrajectoryScene::displayIndicator(bool isOn){
	showIndicator = isOn;
}
