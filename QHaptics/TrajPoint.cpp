#include "QHaptics/TrajPoint.h"

TrajPoint::TrajPoint(){}
TrajPoint::TrajPoint(hduVector3Dd proxyAccelVec, hduVector3Dd proxyPosVec, hduQuaternion proxyRotVec, int sNum, double aVal){
	setData(proxyAccelVec, proxyPosVec, proxyRotVec, sNum);
	alpha=aVal;
}
TrajPoint::TrajPoint(std::ifstream* input){
	setData(input);
}


void TrajPoint::setData(hduVector3Dd accel, hduVector3Dd pos, hduQuaternion rot, int sNum){
	this->proxyAccelVec=accel;
	this->proxyPosVec=pos;
	this->proxyRotVec=rot;
	this->strokeNum = sNum;
}
void TrajPoint::setAccel(hduVector3Dd accel){this->proxyAccelVec=accel;}
void TrajPoint::setPos(hduVector3Dd pos){this->proxyPosVec=pos;}
void TrajPoint::setRot(hduQuaternion rot){this->proxyRotVec=rot;}
void TrajPoint::setStroke(int sNum){this->strokeNum=sNum;}

hduVector3Dd TrajPoint::getAccel(){return this->proxyAccelVec;}
hduVector3Dd TrajPoint::getPos(){return this->proxyPosVec;}
hduQuaternion TrajPoint::getRot(){return this->proxyRotVec;}
int TrajPoint::getStroke(){return strokeNum;}
void TrajPoint::setAlpha(double val){alpha = val;}
double TrajPoint::getAlpha(){return alpha;}

void TrajPoint::setData(std::ifstream* input){
	(*input) >> this->proxyPosVec[0] >> this->proxyPosVec[1] >> this->proxyPosVec[2];
	(*input) >> this->proxyAccelVec[0] >> this->proxyAccelVec[1] >> this->proxyAccelVec[2];
	hduVector3Dd temp;
	double angle;
	(*input) >> angle;
	(*input) >> temp[0] >> temp[1] >> temp[2];
	this->proxyRotVec.fromAxisAngle(temp,angle);
	(*input) >> strokeNum >> alpha;
}

void TrajPoint::writeData(std::ofstream* output){
	(*output) << this->proxyPosVec[0] << " " << this->proxyPosVec[1] << " " << this->proxyPosVec[2] << " ";
	(*output) << this->proxyAccelVec[0] << " " << this->proxyAccelVec[1] << " " << this->proxyAccelVec[2] << " ";	
	(*output) << this->proxyRotVec.s() << " ";
	(*output) << this->proxyRotVec.v()[0] << " "<< this->proxyRotVec.v()[1] << " "<< this->proxyRotVec.v()[2] << " ";
	(*output) << strokeNum << " " << alpha << "\n";
}

bool TrajPoint::operator==(const TrajPoint &other) const {
	if(other.proxyAccelVec[0] == proxyAccelVec[0] && other.proxyAccelVec[1] == proxyAccelVec[1] && other.proxyAccelVec[2] == proxyAccelVec[2] && 
		other.proxyPosVec[0] == proxyPosVec[0] && other.proxyPosVec[1] == proxyPosVec[1] && other.proxyPosVec[2] == proxyPosVec[2] &&
		other.proxyRotVec.s() == proxyRotVec.s() && other.proxyRotVec.v()[0] == proxyRotVec.v()[0] && other.proxyRotVec.v()[1] == proxyRotVec.v()[1] && other.proxyRotVec.v()[2] == proxyRotVec.v()[2]) 
			return true;
	return false;
}

bool TrajPoint::operator!=(const TrajPoint &other) const {
	return !(*this==other);
}

char* TrajPoint::getOutputTitles(){
	return "X-Axis_Position(mm) Y-Axis_Position(mm) Z-Axis_Position(mm) X-Axis_Acceleration(mm/s2) Y-Axis_Acceleration(mm/s2) Z-Axis_Acceleration(mm/s2) Rotation_Quaternion_Scale Rotation_Amt_X-Axis Rotation_Amt_Y-Axis Rotation_Amt_Z-Axis Stroke# Visibility[0-1]";
}
