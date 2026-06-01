#include "QHaptics/CollisionObject.h"	

void CollisionObject::initializeCollisionVars(){
	type = G_OBJECT_TYPE::COLLISION; 
	collDist.set(0,0,0);
	collTransform.set(0,0,0);
	collVerts = 0;
	sHandle = 0;
	collObj = 0;
	colliding = false;
	collidable = true;
	bufferSize = 1; // 1 mm/ms change allowed
}

void CollisionObject::setDeviceMaxValues(HDdouble dMaxStiff,HDdouble dMaxDamp,HDdouble dMaxForce,HDdouble dMaxRamp){
	this->dMaxStiff = dMaxStiff;
	this->dMaxDamp = dMaxDamp;
	this->dMaxForce = dMaxForce;
	this->dMaxRamp = dMaxRamp;
}
CollisionObject::CollisionObject():HObject(){initializeCollisionVars();}
CollisionObject::CollisionObject(GLuint basicDList):HObject(basicDList){initializeCollisionVars();}
CollisionObject::CollisionObject(GLMmodel* amodel):HObject(amodel){initializeCollisionVars();}
CollisionObject::CollisionObject(GLMmodel* amodel, GLuint atexture_id):HObject(amodel,atexture_id){
	initializeCollisionVars();
}
CollisionObject::CollisionObject(GLMmodel* amodel, GLuint atexture_id, bool multi_texture):HObject(amodel,atexture_id,multi_texture){
initializeCollisionVars();
}

bool CollisionObject::isCollidable(){return collidable;}
//TODO: comeback and adjust for transform (possibly)
void CollisionObject::setObjectHandle(DT_ObjectHandle& cObj){
	collObj = cObj; 
}
void CollisionObject::setHapticToGraphicTransform(hduMatrix h2gt){hapticToGraphicTransform = h2gt;}
void CollisionObject::setCollidable(bool isCollide){collidable = isCollide;}
hduVector3Dd CollisionObject::getCollTransform(){return collTransform;}

//WARNING: Synchronization error (due to concurrency) possible
hduVector3Dd CollisionObject::getLastCollDist(){return lastCollDist;}
void CollisionObject::setLastCollDist(double x,double y,double z){lastCollDist.set(x,y,z);}
void CollisionObject::setLastCollDist(hduVector3Dd newVec){lastCollDist.set(newVec[0],newVec[1],newVec[2]);}

//true if a hit, false otherwise
bool CollisionObject::calculateDist(std::vector<CollisionObject*> cObjs){ 

	hduVector3Dd dists;
	hduVector3Dd forces;
	hduMatrix graphicToHaptic = hapticToGraphicTransform.getInverse();

	DT_Vector3 sPoint;
	DT_Vector3 ePoint;
	int hitCount = 0;
	for (std::vector<CollisionObject*>::iterator it = cObjs.begin(); it!=cObjs.end(); ++it) {
		//accumulate a distance vector of all contacting objects
		hduVector3Dd dist, distW, sPointW, ePointW;
		hduVector3Dd force;
		CollisionObject* toCollObj = (*it);

		if(toCollObj != this && toCollObj->collidable && toCollObj->getObjHandle()!=0){ 
			bool hit = DT_GetPenDepth(this->collObj,toCollObj->getObjHandle(),sPoint,ePoint);
			if(hit){
				sPointW.set(sPoint[0],sPoint[1],sPoint[2]);
				ePointW.set(ePoint[0],ePoint[1],ePoint[2]);
				graphicToHaptic.multVecMatrix(sPointW,sPointW);
				graphicToHaptic.multVecMatrix(ePointW,ePointW);

				dist[0] = ePoint[0] - sPoint[0];
				dist[1] = ePoint[1] - sPoint[1];
				dist[2] = ePoint[2] - sPoint[2];

				hduVecSubtract(distW,ePointW,sPointW);
				lastCollDist = toCollObj->getLastCollDist();

				double changeInDist = hduVecMagnitude(distW - lastCollDist);
				double magLast = hduVecMagnitude(lastCollDist);

				if(lastCollDist[0] == 0 && lastCollDist[1] == 0 && lastCollDist[2] == 0){
					toCollObj->setLastCollDist(0.0001,0.0001,0.0001);
					magLast = -1;
				}

				if(magLast > bufferSize/2  || (magLast <= bufferSize/2 && magLast!=-1 && changeInDist < bufferSize)){ 

					hduVecAdd(distW,toCollObj->lastCollDist,distW);
					hduVecScaleInPlace(distW,0.5); // smooth out force effects between frames

					toCollObj->setLastCollDist(distW);				
					
					//found first contact, copy distance
					//if(hduVecMagnitude(distW)<1){}//NoOp
					if(dists[0]==dists[1] && dists[1]==dists[2] && dists[2]==0){
						dists=dist; //copy over dist
						hduVecScale(forces,distW,this->stiffness*toCollObj->stiffness*this->dMaxStiff);
					}
					else{
						//TODO: Comeback to this point. Not sure if correct for multiple points of contact (Distance-wise).
						//different signs in X
						if(dists[0]>=0 != dist[0]>=0){
							dists[0] += dist[0];
						} else { //same signs
							if((dist[0]>0 && dist[0]>dists[0]) || 
							   (dist[0]<0 && dist[0]<dists[0]))
									dists[0] = dist[0];
						}
						forces[0] += this->stiffness*toCollObj->stiffness*this->dMaxStiff* distW[0];

						//different signs in Y
						if(dists[1]>=0 != dist[1]>=0){
							dists[1] += dist[1];
						} else { //same signs
							if((dist[1]>0 && dist[1]>dists[1]) || 
							   (dist[1]<0 && dist[1]<dists[1]))
									dists[1] = dist[1];
						}
						forces[1] += this->stiffness*toCollObj->stiffness*this->dMaxStiff* distW[1];

						//different signs in Z
						if(dists[2]>=0 != dist[2]>=0){
							dists[2] += dist[2];
						} else { //same signs
							if((dist[2]>0 && dist[2]>dists[2]) || 
							   (dist[2]<0 && dist[2]<dists[2]))
									dists[2] = dist[2];
						}
						forces[2] += this->stiffness*toCollObj->stiffness*this->dMaxStiff* distW[2];
					}
					hitCount++;
				} //end if distance change greater that certain threshold

			} else {//end if hit
				toCollObj->setLastCollDist(0,0,0);
			}
		}//end if not self
	}//end object loop

	//hdGetDoublev(HD_CURRENT_VELOCITY,proxyVel);
	//hduVecScale(proxyVel,proxyVel,damping);//damping component	
	
	if(hduVecMagnitude(forces) > dMaxForce){
		hduVecNormalizeInPlace(forces);
		hduVecScaleInPlace(forces,dMaxForce);
	}	
	/*
	//double-check ramping rate...
	hduVector3Dd transForceVec;
	hduVecSubtract(transForceVec, forces, lastAppliedForce);
	double diffMag = hduVecMagnitude(transForceVec);
	if(diffMag > dMaxRamp){
		hduVecScaleInPlace(transForceVec,dMaxRamp);
		hduVecAdd(forces,transForceVec,lastAppliedForce);
	}
	*/

	lastAppliedForce.set(forces[0],forces[1],forces[2]);

	if(!hitCount){
		colliding = false;
		collForce.set(0,0,0);
		collDist.set(0,0,0);
		lastAppliedForce.set(0,0,0);
		return false;
	} else {
		colliding=true;
		collDist = dists;
		collForce = forces;
	}
	
	return true;
}

void CollisionObject::createObjectHandleFromModel(){
	if (model==0) return;
	glmDTConstruct(model,sHandle, vbHandle, collVerts);
	collObj = DT_CreateObject(0, sHandle);
}

void CollisionObject::setForce(HDdouble force[3]){
	force[0] = collForce[0];
	force[1] = collForce[1];
	force[2] = collForce[2];
}

void CollisionObject::setTransform(hduMatrix atransform){
	transform = atransform;
	if(collObj!=0)
		DT_SetMatrixd(collObj, transform);
}

DT_ObjectHandle CollisionObject::getObjHandle(){return collObj;}

void CollisionObject::captureIntials(){
	hlGetDoublev(HL_PROXY_POSITION, initialPos);
	hlGetDoublev(HL_PROXY_ROTATION, initialRot);

	initialTransform = transform;
}

void CollisionObject::updateGraphicTransform(){
	if(colliding){
		collTransform[0] = collDist[0];
		collTransform[1] = collDist[1];
		collTransform[2] = collDist[2];
	}
}

void CollisionObject::updateCollisionTransform(){
	if(collObj==0) return;
	// Calculated delta between current proxy pos and proxy pos at start 
    // of drag.
    hduVector3Dd workPos, proxyPos;
    hdGetDoublev(HD_CURRENT_POSITION, workPos); //in workspace coords.

	hduMatrix workspacePP = hduMatrix::createTranslation(workPos);
	//Converting position from haptic to graphic
	workspacePP.multRight(hapticToGraphicTransform);
	hapticToGraphicTransform.multMatrixVec(workPos,proxyPos);
	proxyPos[0] = workspacePP.get(3,0);
	proxyPos[1] = workspacePP.get(3,1);
	proxyPos[2] = workspacePP.get(3,2);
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
	collNewTransform = initialTransform * deltaMat;
    DT_SetMatrixd(collObj, collNewTransform);
}

void CollisionObject::updateCollisionTransform(HLcache *cache){
	if(collObj==0) return;
	// Calculated delta between current proxy pos and proxy pos at start 
    // of drag.
    hduVector3Dd workPos, proxyPos;
    hlCacheGetDoublev(cache, HL_PROXY_POSITION, workPos); //in workspace coords.

	hduMatrix workspacePP = hduMatrix::createTranslation(workPos);
	//Converting position from haptic to graphic
	workspacePP.multRight(hapticToGraphicTransform);
	hapticToGraphicTransform.multMatrixVec(workPos,proxyPos);
	proxyPos[0] = workspacePP.get(3,0);
	proxyPos[1] = workspacePP.get(3,1);
	proxyPos[2] = workspacePP.get(3,2);
    hduVector3Dd dragDeltaTransl = proxyPos - initialPos;
	hduMatrix deltaRotMat;

	hduQuaternion proxyRotq;
    hlCacheGetDoublev(cache, HL_PROXY_ROTATION, proxyRotq);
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
	collNewTransform = initialTransform * deltaMat;
    DT_SetMatrixd(collObj, collNewTransform);
}

void CollisionObject::drawGraphic(){
	if(!visibility)return;
	glPushAttrib(GL_CURRENT_BIT | GL_ENABLE_BIT | GL_LIGHTING_BIT);
	glPushMatrix();
		if(colliding) glTranslated(collTransform[0], collTransform[1], collTransform[2]);
		glMultMatrixd(transform);
		if(dType == G_OBJECT_DISPLAY_TYPE::MULTI_TEXTURED){
			glActiveTextureARB(GL_TEXTURE1_ARB);
			glEnable(GL_TEXTURE_2D);
			glBindTexture(GL_TEXTURE_2D, texture_id);
			glCallList(modelDList);
			glDisable(GL_TEXTURE_2D);
		}
		else if(dType == G_OBJECT_DISPLAY_TYPE::MULTI_TEXTURED){
			glEnable(GL_TEXTURE_2D);
			glBindTexture(GL_TEXTURE_2D, texture_id);
			glCallList(modelDList);
			glDisable(GL_TEXTURE_2D);
		} 
		else if(dType == G_OBJECT_DISPLAY_TYPE::SMOOTH){
			glColor3d(r,g,b);
			glCallList(modelDList);
		} else {
			glColor3d(r,g,b);
			glCallList(dList);
		}
	glPopMatrix();
	glPopAttrib();
}

void CollisionObject::scale(double x, double y, double z){
	hduMatrix newMat = hduMatrix::createScale(x,y,z);
	this->transform=this->transform.multLeft(newMat);
	if(collObj==0)return;
	DT_SetMatrixd(collObj, transform);
}
void CollisionObject::rotate(double angle, double x, double y, double z){
	hduMatrix newMat = hduMatrix::createRotation(x,y,z,angle/180.0*M_PI);
	this->transform=this->transform.multLeft(newMat);
	if(collObj==0)return;
	DT_SetMatrixd(collObj, transform);
}
void CollisionObject::translate(double x, double y, double z){
	hduMatrix newMat = hduMatrix::createTranslation(x,y,z);
	this->transform=this->transform.multLeft(newMat);
	if(collObj==0)return;
	DT_SetMatrixd(collObj, transform);
}