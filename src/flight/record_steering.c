/* Original C2CA26/C2CA92/C2CAA0 and C2CB82/C2CB86/C2CBBC.
 * Roll and pitch selection retain original signed word comparisons. */
#include "flight/record_steering.h"
#include "game/game_image.h"
#include "game/records.h"
static uint32_t byte_part(uint32_t old,uint32_t v){return (old&0xffffff00u)|(uint8_t)v;}
static uint32_t word_part(uint32_t old,uint32_t v){return (old&0xffff0000u)|(uint16_t)v;}
#define B(field,v) do{w.field=byte_part(w.field,(v));}while(0)
#define W(field,v) do{w.field=word_part(w.field,(v));}while(0)
#define L(field,v) do{w.field=(uint32_t)(v);}while(0)
#define AND(field,v) do{w.field=byte_part(w.field,w.field&(v));}while(0)
#define OR(field,v) do{w.field=byte_part(w.field,w.field|(v));}while(0)
static RecordSteeringState publish_roll(RecordSteeringState w){
 B(controls,w.record->controls);AND(controls,3);OR(controls,w.selection);
 w.record->controls = (uint8_t)w.controls;
 return w;
}
RecordSteeringState select_record_neutral(RecordSteeringState w){
 L(selection,0);return publish_roll(w);
}
RecordSteeringState select_record_roll(RecordSteeringState w){
 L(selection,(int16_t)w.turn==0?0:(int16_t)w.turn<0?4:8);return publish_roll(w);
}
RecordSteeringState select_record_turn(RecordSteeringState w){
 B(selection,w.record->control_flags);AND(selection,0x60);
 if((uint8_t)w.selection==0x60){
  if(!(uint16_t)w.turn){return select_record_neutral(w);}
  if((int16_t)w.turn<0){
   if((int16_t)w.turn>=w.record->u56.s56.f58){return select_record_neutral(w);}
   B(selection,0x40);
  }else{
   if((int16_t)w.turn<=w.record->u56.s56.f58){return select_record_neutral(w);}
   B(selection,0x80);
  }
  W(turn,w.record->angle_z);
  if((int16_t)w.turn>0x3840){if((int16_t)w.turn<=0x7030)OR(selection,8);}
  else{if((int16_t)w.turn>0x50)OR(selection,4);}
  return publish_roll(w);
 }
 {uint8_t flags=w.record->control_flags;
  if(flags&0x80){
   W(selection,w.record->angle_z);
   if((int16_t)w.selection>0x3840){if((int16_t)w.selection<=0x6ef0){L(selection,8);return publish_roll(w);}}
   else{if((int16_t)w.selection>=0x190){L(selection,4);return publish_roll(w);}}
  }
 }
 return select_record_roll(w);
}
static RecordSteeringState pitch_selection(RecordSteeringState w){
 if((int16_t)w.turn<0)L(selection,(int16_t)w.turn<((int16_t)w.record->u56.s56.f56w)?0x20:0);
 else L(selection,(int16_t)w.turn>((int16_t)w.record->u56.s56.f56w)?0x10:0);
 B(controls,w.record->controls);
 AND(controls,(int16_t)w.controls<0?0xcf:3);OR(controls,w.selection);
 w.record->controls = (uint8_t)w.controls;
 return w;
}
RecordSteeringState select_record_pitch(RecordSteeringState w){
 L(controls,0);return pitch_selection(w);
}
RecordSteeringState select_record_pitch_preserving_controls(RecordSteeringState w){
 L(controls,0xffffffffu);return pitch_selection(w);
}
RecordSteeringState select_record_pitch_branch(RecordSteeringState w){
 return select_record_pitch(w);
}
