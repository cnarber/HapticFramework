#include "QHaptics/InteractiveObject.h"

void InteractiveObject::initializeInteractiveVars(){
	type = G_OBJECT_TYPE::INTERACTIVE;
	movable = true;
	moving = false;
	mass = 0;
}

InteractiveObject::InteractiveObject():CollisionObject(){initializeInteractiveVars();}
InteractiveObject::InteractiveObject(GLuint basicDList):CollisionObject(basicDList){initializeInteractiveVars();}
InteractiveObject::InteractiveObject(GLMmodel* amodel):CollisionObject(amodel){initializeInteractiveVars();}
InteractiveObject::InteractiveObject(GLMmodel* amodel, GLuint atexture_id):CollisionObject(amodel,atexture_id){
	initializeInteractiveVars();
}
InteractiveObject::InteractiveObject(GLMmodel* amodel, GLuint atexture_id, bool multi_texture):CollisionObject(amodel,atexture_id,multi_texture){
	initializeInteractiveVars();
}
void InteractiveObject::setMovable(bool isMove){movable = isMove;}
bool InteractiveObject::isMovable(){return movable;}
bool InteractiveObject::isMoving(){return moving;}
void InteractiveObject::grab(){
	touchable=false;
	moving=true;

	this->captureIntials();
}
void InteractiveObject::release(){
	touchable = true;
	moving = false;
	//update transform when release
	if(colliding)
		transform.multLeft(hduMatrix::createTranslation(collTransform));
	collTransform.set(0,0,0);
	this->setLastCollDist(0,0,0);
	if(collObj != 0)
		DT_SetMatrixd(collObj, transform);	
}

void InteractiveObject::updateGraphicTransform(){
	if(colliding){
		collTransform[0] = collDist[0];
		collTransform[1] = collDist[1];
		collTransform[2] = collDist[2];
	} else {collTransform.set(0,0,0);}
	if(moving){
		// Calculated delta between current proxy pos and proxy pos at start 
		// of drag.
		hduVector3Dd proxyPos;
		hlGetDoublev(HL_PROXY_POSITION, proxyPos);
		hduVector3Dd dragDeltaTransl = proxyPos - initialPos;
		hduMatrix deltaRotMat;

		hduQuaternion proxyRotq;
		hlGetDoublev(HL_PROXY_ROTATION, proxyRotq);
		hduQuaternion dragDeltaRot = initialRot.inverse() * proxyRotq;
		dragDeltaRot.normalize();
		dragDeltaRot.toRotationMatrix(deltaRotMat);

		// Want to rotate about the proxy position, not the origin,
		// so need to translate to/from proxy pos.
		hduMatrix toProxy = hduMatrix::createTranslation(-initialPos);
		hduMatrix fromProxy = hduMatrix::createTranslation(initialPos);
		deltaRotMat = toProxy * deltaRotMat * fromProxy;

		// Compose only translation deltas.
		hduMatrix deltaMat = deltaRotMat * hduMatrix::createTranslation(dragDeltaTransl);

		// Apply these deltas to the drag object transform.
		transform = initialTransform * deltaMat;
	}
}
