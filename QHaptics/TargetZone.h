#ifndef TARGET_ZONE_H
#define TARGET_ZONE_H

#include "QHaptics/InteractiveObject.h"

enum ZONE_EVENT {COLLIDE, ALIGN, ALIGN_N_COLLIDE, PERFECT_MATCH};
enum ZONE_RESPONSE {LOCK_OBJ, MATCH_LOCK_OBJ, MATCH_OBJ, COLOR_CHANGE_OBJ, COLOR_CHANGE_ZONE, MODEL_CHANGE_OBJ, MODEL_CHANGE_ZONE};

typedef struct
{
	CollisionObject* obj;
	ZONE_EVENT ze;
	ZONE_RESPONSE zr;
	GLMmodel* model;
	GLuint texID;
	bool isOneShot;
	double r,g,b, tolerance; //tolerance values for roatation ~0.01, and perfect match ~0.09, note perfect match is dependant on translations thus this value may not be good for larger or smaller view frustrums
} ZoneEvent;

class TargetZone : public CollisionObject{
protected:
	std::vector<ZoneEvent> events;
public:
	TargetZone();
	TargetZone(GLuint basicDList);
	TargetZone(GLMmodel* amodel);

	void addZoneEvent(CollisionObject* obj, ZONE_EVENT ze, ZONE_RESPONSE zr, bool isOneShot = false);
	void addZoneEvent(CollisionObject* obj, ZONE_EVENT ze, ZONE_RESPONSE zr, GLMmodel* model, bool isOneShot = false);
	void addZoneEvent(CollisionObject* obj, ZONE_EVENT ze, ZONE_RESPONSE zr, GLMmodel* model, GLuint texID, bool isOneShot = false);
	void addZoneEvent(CollisionObject* obj, ZONE_EVENT ze, ZONE_RESPONSE zr, GLMmodel* model, double tolerance, bool isOneShot = false);
	void addZoneEvent(CollisionObject* obj, ZONE_EVENT ze, ZONE_RESPONSE zr, GLMmodel* model, GLuint texID, double tolerance, bool isOneShot = false);
	void addZoneEvent(CollisionObject* obj, ZONE_EVENT ze, ZONE_RESPONSE zr, double red, double green, double blue, bool isOneShot = false);
	void addZoneEvent(CollisionObject* obj, ZONE_EVENT ze, ZONE_RESPONSE zr, double red, double green, double blue, double tolerance, bool isOneShot = false);
	void addZoneEvent(CollisionObject* obj, ZONE_EVENT ze, ZONE_RESPONSE zr, double tolerance, bool isOneShot = false);
	void removeZoneEvent(CollisionObject* obj, ZONE_EVENT ze, ZONE_RESPONSE zr);
	void setIsOneShot(bool isOn);
	void removeZoneEvent(ZoneEvent ze);
	void removeAllZoneEventResponse(ZONE_RESPONSE zr);
	void removeAllZoneEventType(ZONE_EVENT ze);
	void removeAllZoneEventObj(CollisionObject* obj);
	void clearZoneEvents();
	void initializeInteractiveVars();

	virtual void drawGraphic();

	void performZoneCheck(CollisionObject * obj);

protected:
	void performZoneResponse(ZoneEvent zEvent);
	bool isObjAlign(CollisionObject * obj, double tolerance);
	bool isObjMatch(CollisionObject * obj, double tolerance);
	bool isObjColliding(CollisionObject * obj);
};

#endif