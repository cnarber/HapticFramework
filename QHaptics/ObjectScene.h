#ifndef OBJECT_SCENE_H
#define OBJECT_SCENE_H

#include "QHaptics/FunctionalObject.h"
#include "QHaptics/TargetZone.h"

class ObjectScene{
protected:
	std::vector<GObject *> objects;
	std::vector<CollisionObject *> cObjects;
	std::vector<TargetZone *> zones;
	GObject * primaryObject;
	DT_SceneHandle collScene;	
	DT_RespTableHandle collRespTable;
	DT_ResponseClass collResponseClass;
	HLuint effect;
	HDdouble dMaxStiff,dMaxDamp,dMaxForce,dMaxRamp;
	hduMatrix hapticToGraphicTransform;
public:
	ObjectScene();

	GObject * getPrimaryObject();
	void setHapticToGraphicWorkspace(hduMatrix h2gt);
	void setDeviceMaxValues();
	void addObject(GObject *);
	void removeObject(GObject *);
	void initializeForceEffect(HLcallbackProc callback);
	void endForceEffect();
	void drawGraphic(bool update);
	void collisionResponse(HDdouble force[3], HLcache *cache);
	void drawHaptic();
	void grab(HLuint object);
	GObject* getObject(HLuint object);
	void release();
	void applyPObjectTransform();
	bool checkProperties(G_OBJECT_TYPE type, G_OBJECT_PROPERTY prop, bool value); 
};

#endif