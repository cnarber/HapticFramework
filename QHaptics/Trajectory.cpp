#include "QHaptics/Trajectory.h"
Trajectory::Trajectory(Trajectory const& t){
	trackingWidth = t.trackingWidth;
	currIndex=t.currIndex;
	lastMatch=t.lastMatch;
	magBasedTracking = t.magBasedTracking;
	posContrib=t.posContrib;
	springConst = t.springConst;
	mass = t.mass;
	frameSubInc = t.frameSubInc;
	currStroke=t.currStroke;
	r=t.r;g=t.g;b=t.b;
	name = t.name;
	for(int i=0; i<t.points.size(); i++)
		points.push_back(t.points[i]);
	accelAcc = t.accelAcc;
	posAcc = t.posAcc;
}

Trajectory::Trajectory(){
	trackingWidth = 1;
	currIndex=0;
	lastMatch=-1;
	magBasedTracking = false;
	posContrib=1;
	springConst = 0.15;
	mass = 1;
	frameSubInc = 16;
	currStroke=0;
	r=1;g=1;b=1;
	name = "";
}

Trajectory::Trajectory(double posC, double springC=0.1, double m=1){
	trackingWidth = 0.1;
	currIndex=0;
	lastMatch=-1;
	magBasedTracking = false;
	posContrib=posC;
	springConst = springC;
	mass = m;
	frameSubInc = 16;
	currStroke=0;
	name = "";
}

char* Trajectory::getOutputTitles(){
	return TrajPoint::getOutputTitles();
}

void Trajectory::setPosAccuracy(double pos_acc){posAcc = pos_acc;}
void Trajectory::setAccelAccuracy(double accel_acc){accelAcc = accel_acc;}

double Trajectory::getPosAccuracy(){return posAcc;}
double Trajectory::getAccelAccuracy(){return accelAcc;}

QString Trajectory::getName(){return name;}
void Trajectory::setName(QString newName){name = newName;}

void Trajectory::setFrameRate(int Hz){
	frameSubInc = (int)(1000/(double)Hz);
}
int Trajectory::getFrameRate(){return (int)(100/(double)frameSubInc);}

void Trajectory::setTrackingWidth(double w){trackingWidth = w;}
void Trajectory::setColor(float red, float green, float blue){
	r= red; g = green; b=blue;
}
void Trajectory::getColor(double colorRes[3]){
	colorRes[0]=r; colorRes[1]=g; colorRes[2]=b;
}
void Trajectory::setMagBasedTracking(bool isOn){magBasedTracking = isOn;}
void Trajectory::setHapticToGraphicTransform(hduMatrix h2gt){hapticToGraphicTransform = h2gt;}

int Trajectory::getSize(){return points.size();}

TrajPoint Trajectory::getPointAt(int index){
	if(index < points.size())
		return points[index];
	return 0;
}

TrajPoint Trajectory::getLastPoint(){
	if(points.size())
		return points[points.size()-1];
	return 0;
}

void Trajectory::readFromFile(char*filename){
	points.clear();
	posAcc = accelAcc = 0;
	std::ifstream indata;
	indata.open(filename);
	// file couldn't be opened
	if(!indata) {return;}
	while(!indata.eof()){
		this->points.push_back(TrajPoint(&indata));
	}
	indata.close();
}
void Trajectory::writeToFile(char*filename){
	std::ofstream outdata;
	outdata.open(filename);
	// file couldn't be opened
	if(!outdata) {return;}
	for(std::vector<TrajPoint>::iterator it = points.begin(); it!=points.end(); it++){
		it->writeData(&outdata);
	}
	outdata.close();
}
void Trajectory::writeToFile(std::ofstream* outdata){
	for(std::vector<TrajPoint>::iterator it = points.begin(); it!=points.end(); it++){
		it->writeData(outdata);
	}
}

void Trajectory::setTipOffset(hduVector3Dd offset){
	tipOffset = offset;
}

void Trajectory::captureInfo(HLcache *cache, double showPer){
	hduVector3Dd currPos;
	hduVector3Dd currAccel;
	hduQuaternion currRot;
	hduMatrix tipTransform;
	hduMatrix shiftMat;

    hlCacheGetDoublev(cache, HL_PROXY_ROTATION, currRot);
	hdGetDoublev(HD_LAST_TRANSFORM,tipTransform);

	shiftMat = hduMatrix::createTranslation(tipOffset);
	shiftMat = tipTransform.multLeft(shiftMat);

	currPos[0] = shiftMat.get(3,0);
	currPos[1] = shiftMat.get(3,1);
	currPos[2] = shiftMat.get(3,2);

	if(this->points.size() == 0 ){
		points.push_back(TrajPoint(currAccel,currPos,currRot,currStroke, showPer));
	}
	else{
		hduVector3Dd vel; // for future calcs
		hduVecAdd(vel,points[points.size()-1].getPos(),currPos);
		hduVecScaleInPlace(vel,.5);
		points.push_back(TrajPoint(vel,currPos,currRot,currStroke,showPer));
		hduVecAdd(currAccel,points[points.size()-1].getAccel(),points[points.size()-2].getAccel());
		hduVecScaleInPlace(currAccel,.5);
		points[points.size()-2].setAccel(currAccel);
	}
}

void Trajectory::newStroke(){
	currStroke++;
}

hduVector3Dd Trajectory::calcHGP(int target, hduVector3Dd currPos){
	hduVector3Dd res;
	hduVecSubtract(res, points[target].getPos(), currPos);
	hduVecScaleInPlace(res, this->springConst);
	return res;
}
hduVector3Dd Trajectory::calcHGF(){
	hduVector3Dd res;
	if(lastMatch=-1) return res;
	res = points[lastMatch].getAccel();
	hduVecScaleInPlace(res,mass);
	return res;
}
hduVector3Dd Trajectory::calcResForce(int target, hduVector3Dd currPos){
	hduVector3Dd res;
	hduVector3Dd f1 = calcHGP(target,currPos);
	hduVector3Dd f2 = calcHGF();
	hduVecScaleInPlace(f1,this->posContrib);
	hduVecScaleInPlace(f2,1-this->posContrib);
	hduVecAdd(res,f1,f2);
	return res;
}

void Trajectory::clearPoints(){
	points.clear();
	posAcc = accelAcc = 0;
	currStroke=0;
}

void Trajectory::drawGraphic(){
	glPushAttrib(GL_CURRENT_BIT | GL_ENABLE_BIT | GL_LIGHTING_BIT);	
	glPushMatrix();

	glColor3f(r,g,b);

	glMultMatrixd(hapticToGraphicTransform);

	//For line connection, previous magnitudes are needed (start at zero, since no previous point to
	//gather magnitude)
	double prevXD = 0;
	double prevZD = 0;
	double prevMag = trackingWidth;

	//For each stroke, iterate through the proxy/cursor's transform(position) and connect the lines
	int currNumPoints = points.size();
	for(int j=frameSubInc; j<currNumPoints; j+=frameSubInc){
		//Pull out two points to connect
		TrajPoint pt1 = points[j-frameSubInc];
		TrajPoint pt2 = points[j];
		//find the vector between the two points
		double xD = pt2.getPos()[0]-pt1.getPos()[0];
		double zD = pt2.getPos()[2]-pt1.getPos()[2];
		//make sure there are no overflow probelms when taking square root, i.e. do not render if magnitude is tiny
		if(xD*xD+zD*zD > 0.00001 && pt1.getStroke()==pt2.getStroke() && pt1.getAlpha()==pt2.getAlpha() && pt1.getAlpha()==1){
			//find the magnitude conversion factor if drawing same width line
			double mag = trackingWidth;
			if(!magBasedTracking) mag /= sqrt(xD*xD+zD*zD);
			//draw a quad that connects the previous quad to the new one
			glPushMatrix();
			//draw a back face quad shifted in depth a little bit in case shadowing is desired
			glBegin(GL_QUADS);	
			glVertex3d(pt1.getPos()[0]-prevZD*prevMag,pt1.getPos()[1],pt1.getPos()[2]+prevXD*prevMag);
			glVertex3d(pt1.getPos()[0]+prevZD*prevMag,pt1.getPos()[1],pt1.getPos()[2]-prevXD*prevMag);
			glVertex3d(pt2.getPos()[0]+zD*mag,pt2.getPos()[1],pt2.getPos()[2]-xD*mag);
			glVertex3d(pt2.getPos()[0]-zD*mag,pt2.getPos()[1],pt2.getPos()[2]+xD*mag);
			glEnd();
			
			glTranslated(0,0,+0.1);
			glBegin(GL_QUADS);	
			glVertex3d(pt1.getPos()[0]+prevZD*prevMag,pt1.getPos()[1],pt1.getPos()[2]-prevXD*prevMag);
			glVertex3d(pt1.getPos()[0]-prevZD*prevMag,pt1.getPos()[1],pt1.getPos()[2]+prevXD*prevMag);
			glVertex3d(pt2.getPos()[0]-zD*mag,pt2.getPos()[1],pt2.getPos()[2]+xD*mag);
			glVertex3d(pt2.getPos()[0]+zD*mag,pt2.getPos()[1],pt2.getPos()[2]-xD*mag);	
			glEnd();

			//update the previous magnitudes so that teh next quad will be connected
			prevXD=xD;
			prevZD=zD;
			prevMag=mag;
			glPopMatrix();
		}						
	}
	
    glPopMatrix();
    glPopAttrib();
}

bool Trajectory::operator==(const Trajectory &other) const {
	if(points.size() != other.points.size()) return false;
	for(int i=0; i<other.points.size(); i++){
		if(other.points[i]!=points[i]) return false;
	}
	return true;
}

bool Trajectory::operator!=(const Trajectory &other) const {
	return !(*this==other);
}

hduVector3Dd Trajectory::getGraphicPosAt(int index){
	hduVector3Dd gPos;
	if(index>=this->points.size()) return gPos;
	this->hapticToGraphicTransform.multVecMatrix(points[index].getPos(),gPos);
	return gPos;
}