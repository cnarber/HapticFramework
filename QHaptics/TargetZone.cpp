#include "QHaptics/TargetZone.h"

void TargetZone::initializeInteractiveVars(){
	type = G_OBJECT_TYPE::ZONE;
	collidable = false;
	touchable = false;
	visibility = false;
	r = 0.25; g = 0.5; b = 1.0;
}

TargetZone::TargetZone():CollisionObject(){initializeInteractiveVars();}
TargetZone::TargetZone(GLuint basicDList):CollisionObject(basicDList){initializeInteractiveVars();}
TargetZone::TargetZone(GLMmodel* amodel):CollisionObject(amodel){initializeInteractiveVars();}

void TargetZone::drawGraphic(){
	if(!visibility)return;
	glPushAttrib(GL_CURRENT_BIT | GL_ENABLE_BIT | GL_LIGHTING_BIT);
	glPushMatrix();
		glMultMatrixd(transform);
		glScaled(sFactor,sFactor,sFactor);
		if(dType != G_OBJECT_DISPLAY_TYPE::BASIC){
			glColor3d(r,g,b);
			glCallList(modelDList);
		}
		else{
			glColor3d(r,g,b);
			glCallList(dList);
		}
	glPopMatrix();
	glPopAttrib();
}

void TargetZone::performZoneCheck(CollisionObject * obj){
	for(std::vector<ZoneEvent>::iterator it = events.begin(); it!=events.end(); it++){
		if(it->obj == obj){
			//Object found in monitoring vector...perform check for event, and perform response
			if((it->ze == ZONE_EVENT::PERFECT_MATCH && this->isObjMatch(obj,it->tolerance)) ||
			   (it->ze == ZONE_EVENT::ALIGN_N_COLLIDE && this->isObjAlign(obj,it->tolerance) && this->isObjColliding(obj)) ||
			   (it->ze == ZONE_EVENT::ALIGN && this->isObjAlign(obj,it->tolerance)) ||
			   (it->ze == ZONE_EVENT::COLLIDE && this->isObjColliding(obj))){ //Add more event checking as they are designed.
					performZoneResponse(*it);
			}	// end event checking			
		} // end obj matching
	} // end zone iteration
}

void TargetZone::performZoneResponse(ZoneEvent zEvent){
	if(zEvent.isOneShot) this->removeZoneEvent(zEvent);
	if(zEvent.zr == LOCK_OBJ){
		if(zEvent.obj->getType() >= G_OBJECT_TYPE::INTERACTIVE)
			((InteractiveObject*)zEvent.obj)->setMovable(false);
	}
	if(zEvent.zr == MATCH_LOCK_OBJ){
		if(zEvent.obj->getType() >= G_OBJECT_TYPE::INTERACTIVE)
			((InteractiveObject*)zEvent.obj)->setMovable(false);
		zEvent.obj->setTransform(this->transform);
	}
	if(zEvent.zr == MATCH_OBJ){zEvent.obj->setTransform(this->transform);}
	if(zEvent.zr == COLOR_CHANGE_OBJ){zEvent.obj->changeColor(zEvent.r,zEvent.g,zEvent.b);}
	if(zEvent.zr == COLOR_CHANGE_ZONE){this->changeColor(zEvent.r,zEvent.g,zEvent.b);}
	if(zEvent.zr == MODEL_CHANGE_ZONE){
		this->setModel(zEvent.model);
		if(zEvent.texID != -1) this->setTexture(zEvent.texID);
		//this->createObjectHandleFromModel();
	}
	if(zEvent.zr == MODEL_CHANGE_OBJ){
		zEvent.obj->setModel(zEvent.model);
		if(zEvent.texID != -1) zEvent.obj->setTexture(zEvent.texID);
		//zEvent.obj->createObjectHandleFromModel();
	}
}

/*
 *
 *	Checking for event occurance on specific objects
 *
 */
bool TargetZone::isObjAlign(CollisionObject * obj, double tolerance){
	hduQuaternion quat;
	obj->getTransform().getRotation(quat);
	hduMatrix rot1 = hduMatrix::createRotation(quat.v(),quat.s());
	transform.getRotation(quat);
	hduMatrix rot2 = hduMatrix::createRotation(quat.v(),quat.s());
	return rot1.compare(rot2, tolerance);
}
bool TargetZone::isObjMatch(CollisionObject * obj, double tolerance){
	return obj->getTransform().compare(transform, tolerance);
}
bool TargetZone::isObjColliding(CollisionObject * obj){
	DT_Vector3 sPoint;
	DT_Vector3 ePoint;
	return DT_GetPenDepth(this->collObj,obj->getObjHandle(),sPoint,ePoint);
}

/*
 *
 *	Zone Event Management
 *
 */

void TargetZone::addZoneEvent(CollisionObject* obj, ZONE_EVENT ze, ZONE_RESPONSE zr, GLMmodel* model, GLuint texID, bool isOneShot){
	ZoneEvent zEvent;
	zEvent.obj = obj;
	zEvent.ze = ze;
	zEvent.zr = zr;
	zEvent.model = model;
	zEvent.r = zEvent.g = zEvent.b = 1;
	zEvent.texID = texID;
	zEvent.isOneShot = isOneShot;
		//Allotting Default values to the tolerance measure based on default frustrum
	if(ze == ZONE_EVENT::ALIGN || ze == ZONE_EVENT::ALIGN_N_COLLIDE)
		zEvent.tolerance = 0.01;
	else if(ze == ZONE_EVENT::PERFECT_MATCH)
		zEvent.tolerance = 0.09;
	else
		zEvent.tolerance = 0;
	events.push_back(zEvent);
}
void TargetZone::addZoneEvent(CollisionObject* obj, ZONE_EVENT ze, ZONE_RESPONSE zr, GLMmodel* model, bool isOneShot){
	ZoneEvent zEvent;
	zEvent.obj = obj;
	zEvent.ze = ze;
	zEvent.zr = zr;
	zEvent.model = model;
	zEvent.texID = -1;
	zEvent.isOneShot = isOneShot;
	zEvent.r = zEvent.g = zEvent.b = 1;
		//Allotting Default values to the tolerance measure based on default frustrum
	if(ze == ZONE_EVENT::ALIGN || ze == ZONE_EVENT::ALIGN_N_COLLIDE)
		zEvent.tolerance = 0.01;
	else if(ze == ZONE_EVENT::PERFECT_MATCH)
		zEvent.tolerance = 0.09;
	else
		zEvent.tolerance = 0;
	events.push_back(zEvent);
}

void TargetZone::addZoneEvent(CollisionObject* obj, ZONE_EVENT ze, ZONE_RESPONSE zr, GLMmodel* model, GLuint texID, double tolerance, bool isOneShot){
	ZoneEvent zEvent;
	zEvent.obj = obj;
	zEvent.ze = ze;
	zEvent.zr = zr;
	zEvent.model = model;
	zEvent.texID = texID;
	zEvent.isOneShot = isOneShot;
	zEvent.r = zEvent.g = zEvent.b = 1;
	zEvent.tolerance = tolerance;
	events.push_back(zEvent);
}
void TargetZone::addZoneEvent(CollisionObject* obj, ZONE_EVENT ze, ZONE_RESPONSE zr, GLMmodel* model, double tolerance, bool isOneShot){
	ZoneEvent zEvent;
	zEvent.obj = obj;
	zEvent.ze = ze;
	zEvent.zr = zr;
	zEvent.model = model;
	zEvent.texID = -1;
	zEvent.isOneShot = isOneShot;
	zEvent.r = zEvent.g = zEvent.b = 1;
	zEvent.tolerance = tolerance;
	events.push_back(zEvent);
}
void TargetZone::addZoneEvent(CollisionObject* obj, ZONE_EVENT ze, ZONE_RESPONSE zr, bool isOneShot){
	ZoneEvent zEvent;
	zEvent.obj = obj;
	zEvent.ze = ze;
	zEvent.zr = zr;
	zEvent.model = 0;
	zEvent.texID = -1;
	zEvent.isOneShot = isOneShot;
	zEvent.r = zEvent.g = zEvent.b = 1;
	//Allotting Default values to the tolerance measure based on default frustrum
	if(ze == ZONE_EVENT::ALIGN || ze == ZONE_EVENT::ALIGN_N_COLLIDE)
		zEvent.tolerance = 0.01;
	else if(ze == ZONE_EVENT::PERFECT_MATCH)
		zEvent.tolerance = 0.09;
	else
		zEvent.tolerance = 0;
	events.push_back(zEvent);
}
void TargetZone::addZoneEvent(CollisionObject* obj, ZONE_EVENT ze, ZONE_RESPONSE zr, double red, double green, double blue, double tolerance, bool isOneShot){
	ZoneEvent zEvent;
	zEvent.obj = obj;
	zEvent.ze = ze;
	zEvent.zr = zr;
	zEvent.model = 0;
	zEvent.texID = -1;
	zEvent.isOneShot = isOneShot;
	zEvent.r = red; zEvent.g = green; zEvent.b = blue;
	zEvent.tolerance = tolerance;
	events.push_back(zEvent);
}
void TargetZone::addZoneEvent(CollisionObject* obj, ZONE_EVENT ze, ZONE_RESPONSE zr, double red, double green, double blue, bool isOneShot){
	ZoneEvent zEvent;
	zEvent.obj = obj;
	zEvent.ze = ze;
	zEvent.zr = zr;
	zEvent.model = 0;
	zEvent.texID = -1;
	zEvent.isOneShot = isOneShot;
	zEvent.r = red; zEvent.g = green; zEvent.b = blue;
	//Allotting Default values to the tolerance measure based on default frustrum
	if(ze == ZONE_EVENT::ALIGN || ze == ZONE_EVENT::ALIGN_N_COLLIDE)
		zEvent.tolerance = 0.01;
	else if(ze == ZONE_EVENT::PERFECT_MATCH)
		zEvent.tolerance = 0.09;
	else
		zEvent.tolerance = 0;
	events.push_back(zEvent);
}
void TargetZone::addZoneEvent(CollisionObject* obj, ZONE_EVENT ze, ZONE_RESPONSE zr, double tolerance, bool isOneShot){
	ZoneEvent zEvent;
	zEvent.obj = obj;
	zEvent.ze = ze;
	zEvent.zr = zr;
	zEvent.model = 0;
	zEvent.texID = -1;
	zEvent.isOneShot = isOneShot;
	zEvent.r = zEvent.g = zEvent.b = 1;
	zEvent.tolerance = tolerance;
	events.push_back(zEvent);
}
void TargetZone::removeZoneEvent(ZoneEvent ze){
	for(std::vector<ZoneEvent>::iterator it = events.begin(); it!=events.end(); it++){
		if(&(*it) == &ze){
			events.erase(it);
			return;
		}
	}
}
void TargetZone::removeZoneEvent(CollisionObject* obj, ZONE_EVENT ze, ZONE_RESPONSE zr){
	std::vector<ZoneEvent> newEvents, temp;
	for(std::vector<ZoneEvent>::iterator it = events.begin(); it!=events.end(); it++){
		if(it->obj != obj && it->ze != ze && it->zr != zr) newEvents.push_back(*it);
	}
	temp = events;
	events = newEvents;
	temp.clear();
}
void TargetZone::removeAllZoneEventResponse(ZONE_RESPONSE zr){
	std::vector<ZoneEvent> newEvents, temp;
	for(std::vector<ZoneEvent>::iterator it = events.begin(); it!=events.end(); it++){
		if(it->zr != zr) newEvents.push_back(*it);
	}
	temp = events;
	events = newEvents;
	temp.clear();	
}
void TargetZone::removeAllZoneEventType(ZONE_EVENT ze){
	std::vector<ZoneEvent> newEvents, temp;
	for(std::vector<ZoneEvent>::iterator it = events.begin(); it!=events.end(); it++){
		if(it->ze != ze) newEvents.push_back(*it);
	}
	temp = events;
	events = newEvents;
	temp.clear();	
}
void TargetZone::removeAllZoneEventObj(CollisionObject* obj){
	std::vector<ZoneEvent> newEvents, temp;
	for(std::vector<ZoneEvent>::iterator it = events.begin(); it!=events.end(); it++){
		if(it->obj != obj) newEvents.push_back(*it);
	}
	temp = events;
	events = newEvents;
	temp.clear();	
}
void TargetZone::clearZoneEvents(){
	events.clear();
}