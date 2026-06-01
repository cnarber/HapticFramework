#include "QHaptics/FunctionalObject.h"

void FunctionalObject::initializeInteractiveVars(){
	constType = CONSTRAINT_TYPE::NONE;
	usability = OBJ_USABILITY::SIMPLE;
}

FunctionalObject::FunctionalObject():InteractiveObject(){initializeInteractiveVars();}
FunctionalObject::FunctionalObject(GLuint basicDList):InteractiveObject(basicDList){initializeInteractiveVars();}
FunctionalObject::FunctionalObject(GLMmodel* amodel):InteractiveObject(amodel){initializeInteractiveVars();}
FunctionalObject::FunctionalObject(GLMmodel* amodel, GLuint atexture_id):InteractiveObject(amodel,atexture_id){
	initializeInteractiveVars();
}

void FunctionalObject::setUsability(OBJ_USABILITY use){
	//verify that the vectors for alignment are non-zero
	if((use == OBJ_USABILITY::ORIENTATIONALLY || use == OBJ_USABILITY::FULLY_USEABLE) && 
	   ((lockOnDirection[0]==0 && lockOnDirection[1]==0 && lockOnDirection[2]==0) ||
	   (lockOnNormal[0]==0 && lockOnNormal[1]==0 && lockOnNormal[2]==0))) return;
	this->usability = use;
}
void FunctionalObject::setConstraint(CONSTRAINT_TYPE cType){
	//verify that the axis is non-zero
	if(cType == CONSTRAINT_TYPE::AXIAL && constraintAxis[0]==0 && constraintAxis[1]==0 && constraintAxis[2]) return;
	this->constType = cType;
}

void FunctionalObject::setLockingPos(hduVector3Dd &pos, bool lockPos){
	this->lockOnPoint = pos;
	if(lockPos) usability = OBJ_USABILITY::POSITIONALLY;
}
void FunctionalObject::setLockingOrien(hduVector3Dd &direction, hduVector3Dd &norm, bool lockOrien){
	this->lockOnDirection = direction;
	this->lockOnNormal = norm;
	if(lockOrien && 
	   (!(lockOnDirection[0]==0 && lockOnDirection[1]==0 && lockOnDirection[2]==0) &&
	   !(lockOnNormal[0]==0 && lockOnNormal[1]==0 && lockOnNormal[2]==0))) usability = OBJ_USABILITY::ORIENTATIONALLY;
}
void FunctionalObject::setLocking(hduVector3Dd &pos, hduVector3Dd &direction, hduVector3Dd &norm, bool lockFull){
	this->lockOnPoint = pos;
	this->lockOnDirection = direction;
	this->lockOnNormal = norm;
	if(lockFull && 
	   (!(lockOnDirection[0]==0 && lockOnDirection[1]==0 && lockOnDirection[2]==0) &&
	   !(lockOnNormal[0]==0 && lockOnNormal[1]==0 && lockOnNormal[2]==0))) usability = OBJ_USABILITY::FULLY_USEABLE;
}

void FunctionalObject::setConstraintPos(hduVector3Dd &pos, bool ballConst){
	this->constraintPoint = pos;
	if(ballConst) this->constType = CONSTRAINT_TYPE::BALL;
}
void FunctionalObject::setConstraintAxis(hduVector3Dd &axis, bool axialConst){
	this->constraintAxis = axis;
	if(axialConst && !(constraintAxis[0]=0 && constraintAxis[1]==0 && constraintAxis[2])) this->constType = CONSTRAINT_TYPE::AXIAL;
}
void FunctionalObject::setConstraintFull(hduVector3Dd &pos, hduVector3Dd &axis, bool hingeConst){
	this->constraintPoint = pos;
	this->constraintAxis = axis;
	if(hingeConst && !(constraintAxis[0]=0 && constraintAxis[1]==0 && constraintAxis[2])) this->constType = CONSTRAINT_TYPE::HINGE;
}

void FunctionalObject::grab(){
	touchable=false;
	moving=true;
	//Use the locking mechanism
	hduMatrix deltaMat;
	hlGetDoublev(HL_PROXY_POSITION, initialPos);
	hlGetDoublev(HL_PROXY_ROTATION, initialRot);

	hduVector3Dd loPoint, loDirection, loNormal;
	hduMatrix rotMat;
	transform.getRotationMatrix(rotMat);
	transform.multVecMatrix(this->lockOnPoint, loPoint);
	rotMat.multVecMatrix(this->lockOnDirection, loDirection);
	rotMat.multVecMatrix(this->lockOnNormal, loNormal);
	loDirection.normalize();
	loNormal.normalize();

	hduMatrix trans = hduMatrix::createTranslation(initialPos - loPoint);
	
	
	if(usability>=OBJ_USABILITY::POSITIONALLY && 
	   (!(lockOnDirection[0]==0 && lockOnDirection[1]==0 && lockOnDirection[2]==0) &&
		!(lockOnNormal[0]==0 && lockOnNormal[1]==0 && lockOnNormal[2]==0))){

		//finding the rotation of the original (0,0,-1), (0,1,0) to the specified direction and normal
		/*hduVector3Dd oDir = hduVector3Dd(0,0,-1);
		hduVector3Dd oNorm = hduVector3Dd(0,1,0);
		hduVector3Dd oCross = hduVector3Dd(-1,0,0);*/

		hduVector3Dd loCross = loNormal.crossProduct(loDirection);

		rotMat = hduMatrix(-loDirection[2], -loNormal[2], -loCross[2],0,
						   loDirection[1], loNormal[1], loCross[1],0,
						   -loDirection[0], -loNormal[0], -loCross[0],0,
						   0,0,0,1);

		hduQuaternion proxyRotq(rotMat);
		hduMatrix deltaRotMat;		
		
		hduQuaternion dragDeltaRot = proxyRotq.inverse()*initialRot;
		dragDeltaRot.normalize();
		dragDeltaRot.toRotationMatrix(deltaRotMat);

		// Want to rotate about the proxy position, not the origin,
		// so need to translate to/from proxy pos.
		hduMatrix toProxy = hduMatrix::createTranslation(-loPoint);
		hduMatrix fromProxy = hduMatrix::createTranslation(loPoint);
		deltaRotMat = toProxy * deltaRotMat * fromProxy;

		if(usability == OBJ_USABILITY::FULLY_USEABLE)
			deltaMat = deltaRotMat* trans; // lock both
		else
			deltaMat = deltaRotMat*hduMatrix::createTranslation(0,0,0); // lock orientation
	

	} else if(usability == OBJ_USABILITY::POSITIONALLY){
		deltaMat = trans; // lock position
	}

//	 Apply these deltas to the drag object transform.
	transform = transform * deltaMat;
	
	initialTransform = transform;
}
void FunctionalObject::release(){
	InteractiveObject::release();
}
void FunctionalObject::updateGraphicTransform(){
	InteractiveObject::updateGraphicTransform();
}