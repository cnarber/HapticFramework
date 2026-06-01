#ifndef COLLISION_OBJECT_H
#define COLLISION_OBJECT_H

#include "QHaptics/HObject.h"

class CollisionObject : public HObject {
protected:
	hduVector3Dd lastCollDist;
	HDdouble dMaxStiff,dMaxDamp,dMaxForce,dMaxRamp;
	hduVector3Dd collDist;
	hduVector3Dd collTransform;
	hduVector3Dd collForce, lastAppliedForce;
	DT_ObjectHandle collObj;
	DT_ShapeHandle sHandle;
	double bufferSize;
	DT_Vector3* collVerts;
	DT_VertexBaseHandle vbHandle;
	hduMatrix hapticToGraphicTransform;
	hduVector3Dd initialPos;
	hduQuaternion initialRot;
	hduMatrix initialTransform, collNewTransform;
	bool colliding;
	bool collidable;
public:
	CollisionObject();
	CollisionObject(GLuint basicDList);
	CollisionObject(GLMmodel* amodel);
	CollisionObject(GLMmodel* amodel, GLuint atexture_id);
	CollisionObject(GLMmodel* amodel, GLuint atexture_id, bool multi_texture);

	virtual void scale(double x, double y, double z);
	virtual void rotate(double angle, double x, double y, double z);
	virtual void translate(double x, double y, double z);
	
	hduVector3Dd getLastCollDist();
	void setLastCollDist(double x,double y,double z);
	void setLastCollDist(hduVector3Dd);
	void setDeviceMaxValues(HDdouble dMaxStiff,HDdouble dMaxDamp,HDdouble dMaxForce,HDdouble dMaxRamp);
	void createObjectHandleFromModel();
	void setObjectHandle(DT_ObjectHandle &cObj);
	void setHapticToGraphicTransform(hduMatrix h2gt);
	bool calculateDist(std::vector<CollisionObject*> objs); //true if a hit, false otherwise
	void updateCollisionTransform(HLcache *cache);
	void updateCollisionTransform();
	virtual void updateGraphicTransform();
	hduVector3Dd getCollTransform();
	void captureIntials();	
	void setCollidable(bool isCollide);
	virtual void drawGraphic();
	virtual void setTransform(hduMatrix atransform);
	DT_ObjectHandle getObjHandle();
	void setForce(HDdouble force[3]);
	bool isCollidable();
protected:
	void initializeCollisionVars();
};

#endif