#include "QHaptics/ObjectScene.h"

ObjectScene::ObjectScene(){
	collScene = DT_CreateScene();	
	collRespTable = DT_CreateRespTable();
	collResponseClass = DT_GenResponseClass(collRespTable);
	primaryObject=0;
	effect = 0;
}

void ObjectScene::setDeviceMaxValues(){
	hdGetDoublev(HD_NOMINAL_MAX_DAMPING,&dMaxDamp);
	dMaxDamp=-dMaxDamp;
	hdGetDoublev(HD_FORCE_RAMPING_RATE,&dMaxRamp);
	hdGetDoublev(HD_NOMINAL_MAX_FORCE,&dMaxForce);
	hdGetDoublev(HD_NOMINAL_MAX_STIFFNESS,&dMaxStiff);
	for(std::vector<CollisionObject*>::iterator it = cObjects.begin(); it!=cObjects.end(); ++it)
		(*it)->setDeviceMaxValues(dMaxStiff,dMaxDamp,dMaxForce,dMaxRamp);
	for(std::vector<TargetZone*>::iterator it = zones.begin(); it!=zones.end(); ++it)
		(*it)->setDeviceMaxValues(dMaxStiff,dMaxDamp,dMaxForce,dMaxRamp);
}

void ObjectScene::addObject(GObject * obj){
	if(obj->getType()>=G_OBJECT_TYPE::COLLISION){
		//add to both vectors and add to collision 
		if(((CollisionObject*)obj)->getObjHandle()!=0)
			DT_AddObject(collScene, ((CollisionObject*)obj)->getObjHandle());
		((CollisionObject*)obj)->setDeviceMaxValues(dMaxStiff,dMaxDamp,dMaxForce,dMaxRamp);
		((CollisionObject*)obj)->setHapticToGraphicTransform(hapticToGraphicTransform);
		if(obj->getType()==G_OBJECT_TYPE::ZONE)
			zones.push_back((TargetZone*)obj);		
		else
			cObjects.push_back((CollisionObject*)obj);		
	}
	objects.push_back(obj);
}

GObject* ObjectScene::getObject(HLuint object){
	for(std::vector<GObject*>::iterator it = objects.begin(); it!=objects.end(); ++it)
		if((*it)->getType()>=G_OBJECT_TYPE::HAPTIC && ((HObject*)(*it))->getShapeId() == object)
			return (*it);
	return 0;
}

GObject * ObjectScene::getPrimaryObject(){return primaryObject;}


void ObjectScene::setHapticToGraphicWorkspace(hduMatrix h2gt){
	for(std::vector<CollisionObject*>::iterator it = cObjects.begin(); it!=cObjects.end(); ++it)
		(*it)->setHapticToGraphicTransform(h2gt);
	for(std::vector<TargetZone*>::iterator it = zones.begin(); it!=zones.end(); ++it)
		(*it)->setHapticToGraphicTransform(h2gt);
	hapticToGraphicTransform = h2gt;
}

void ObjectScene::removeObject(GObject * obj){
	if(obj->getType()>=G_OBJECT_TYPE::COLLISION){
		//remove to both vectors and remove to collision 
		DT_RemoveObject(collScene, ((CollisionObject*)obj)->getObjHandle());
		if(obj->getType()==G_OBJECT_TYPE::ZONE){
			for(std::vector<TargetZone*>::iterator it = zones.begin(); it!=zones.end(); ++it)
				if(*it == obj){
					zones.erase(it);
					it--;
				}
		} else {
			for(std::vector<CollisionObject*>::iterator it = cObjects.begin(); it!=cObjects.end(); ++it)
				if(*it == (CollisionObject*)obj){
					cObjects.erase(it);
					it--;
				}
		}
	}	
	for(std::vector<GObject*>::iterator it = objects.begin(); it!=objects.end(); ++it)
		if(*it == obj){
			objects.erase(it);
			it--;
		}
}

void ObjectScene::initializeForceEffect(HLcallbackProc callback){
	effect = hlGenEffects(1);

	hlBeginFrame();
	hlCallback(HL_EFFECT_COMPUTE_FORCE, callback, (void*)this);
	hlStartEffect(HL_EFFECT_CALLBACK, effect);
	hlEndFrame();
}

void ObjectScene::endForceEffect(){
	if(effect){
		hlBeginFrame();
		hlStopEffect(effect);
		hlEndFrame();

		hlDeleteEffects(effect, 1);
	}
}

void ObjectScene::drawHaptic(){
	if(primaryObject) return;
	for(std::vector<GObject*>::iterator it = objects.begin(); it!=objects.end(); ++it)
		if((*it)->getType()>=G_OBJECT_TYPE::HAPTIC){
			((HObject*)(*it))->drawHaptic();
		}
}

void ObjectScene::grab(HLuint object){
	for(std::vector<GObject*>::iterator it = objects.begin(); it!=objects.end(); ++it)
		if((*it)->getType()>=G_OBJECT_TYPE::INTERACTIVE){
			InteractiveObject * io = (InteractiveObject*)(*it);
			if(io->isMovable() && io->getShapeId()==object){
				io->grab();
				primaryObject = *it;
			}
		}
}
void ObjectScene::release(){
	if(primaryObject){
		if(primaryObject->getType() >= G_OBJECT_TYPE::INTERACTIVE){
			((InteractiveObject*)primaryObject)->release();
		}
		primaryObject=0;
	}
}

void ObjectScene::drawGraphic(bool update){
	//Update Collision Scene and Update Primary Object if need be
	if(update && primaryObject){	
		if(primaryObject->getType() >= G_OBJECT_TYPE::COLLISION){
			//bool hit = ((CollisionObject*)primaryObject)->calculateDist(cObjects);
			((CollisionObject*)primaryObject)->updateGraphicTransform();
			for(std::vector<TargetZone*>::iterator it = zones.begin(); it!=zones.end(); ++it)
				(*it)->performZoneCheck((CollisionObject*)primaryObject);
		}
		if(primaryObject->getType() >= G_OBJECT_TYPE::INTERACTIVE){
			if(!((InteractiveObject*)primaryObject)->isMovable())
				this->release();
		}		
	}	

	//draw all images
	for(std::vector<GObject*>::iterator it = objects.begin(); it!=objects.end(); ++it)
		(*it)->drawGraphic();
}

void ObjectScene::collisionResponse(HDdouble force[3], HLcache *cache){
	if(primaryObject){
		if(primaryObject->getType() >= G_OBJECT_TYPE::COLLISION){
			CollisionObject* co = (CollisionObject*)primaryObject;
			co->updateCollisionTransform(cache);
			bool hit = co->calculateDist(cObjects);
			
			if(hit){
				co->setForce(force);
			}
		}
	}
}

void ObjectScene::applyPObjectTransform(){
	if(primaryObject){
		if(primaryObject->getType() >= G_OBJECT_TYPE::COLLISION){
			hduVector3Dd adj = ((CollisionObject*)primaryObject)->getCollTransform();
			glTranslated(adj[0],adj[1],adj[2]);
		}
	}
}

bool ObjectScene::checkProperties(G_OBJECT_TYPE type, G_OBJECT_PROPERTY prop, bool value){
	for(std::vector<GObject*>::iterator it = objects.begin(); it!=objects.end(); ++it){
		if((*it)->getType() >= type){
			if(prop == G_OBJECT_PROPERTY::IS_VISIBLE && (*it)->isVisibile()!=value) return false;
			if(prop == G_OBJECT_PROPERTY::IS_TOUCHABLE && (*it)->getType()>=G_OBJECT_TYPE::HAPTIC && ((HObject*)(*it))->isTouchable()!=value) return false;
			if(prop == G_OBJECT_PROPERTY::IS_COLLIDABLE && (*it)->getType()>=G_OBJECT_TYPE::COLLISION && ((CollisionObject*)(*it))->isCollidable()!=value) return false;
			if(prop == G_OBJECT_PROPERTY::IS_MOVEABLE && (*it)->getType()>=G_OBJECT_TYPE::INTERACTIVE && ((InteractiveObject*)(*it))->isMovable()!=value) return false;
		}
	}
	return true;
}