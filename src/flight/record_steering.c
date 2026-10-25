/* Original C2CA26/C2CA92/C2CAA0 and C2CB82/C2CB86/C2CBBC.
 * Roll and pitch selection retain original signed word comparisons. */
#include "flight/record_steering.h"
#include "game/game_image.h"
#include "game/records.h"
static uint32_t byte_part(uint32_t old,uint32_t v){return (old&0xffffff00u)|(uint8_t)v;}
static uint32_t word_part(uint32_t old,uint32_t v){return (old&0xffff0000u)|(uint16_t)v;}
static RecordSteeringState publish_roll(RecordSteeringState w){
 w.controls=byte_part(w.controls,(w.record->controls));w.controls=byte_part(w.controls,w.controls&(3));w.controls=byte_part(w.controls,w.controls|(w.selection));
 w.record->controls = (uint8_t)w.controls;
 return w;
}
RecordSteeringState select_record_neutral(RecordSteeringState w){
 w.selection=0;return publish_roll(w);
}
RecordSteeringState select_record_roll(RecordSteeringState w){
 w.selection=(uint32_t)((int16_t)w.turn==0?0:(int16_t)w.turn<0?4:8);return publish_roll(w);
}
RecordSteeringState select_record_turn(RecordSteeringState w){
 w.selection=byte_part(w.selection,(w.record->control_flags));w.selection=byte_part(w.selection,w.selection&(0x60));
 if((uint8_t)w.selection==0x60){
  if(!(uint16_t)w.turn){return select_record_neutral(w);}
  if((int16_t)w.turn<0){
   if((int16_t)w.turn>=w.record->u56.s56.f58){return select_record_neutral(w);}
   w.selection=byte_part(w.selection,(0x40));
  }else{
   if((int16_t)w.turn<=w.record->u56.s56.f58){return select_record_neutral(w);}
   w.selection=byte_part(w.selection,(0x80));
  }
  w.turn=word_part(w.turn,(w.record->angle_z));
  if((int16_t)w.turn>0x3840){if((int16_t)w.turn<=0x7030)w.selection=byte_part(w.selection,w.selection|(8));}
  else{if((int16_t)w.turn>0x50)w.selection=byte_part(w.selection,w.selection|(4));}
  return publish_roll(w);
 }
 {uint8_t flags=w.record->control_flags;
  if(flags&0x80){
   w.selection=word_part(w.selection,(w.record->angle_z));
   if((int16_t)w.selection>0x3840){if((int16_t)w.selection<=0x6ef0){w.selection=8;return publish_roll(w);}}
   else{if((int16_t)w.selection>=0x190){w.selection=4;return publish_roll(w);}}
  }
 }
 return select_record_roll(w);
}
static RecordSteeringState pitch_selection(RecordSteeringState w){
 if((int16_t)w.turn<0)w.selection=(uint32_t)((int16_t)w.turn<((int16_t)w.record->u56.s56.f56w)?0x20:0);
 else w.selection=(uint32_t)((int16_t)w.turn>((int16_t)w.record->u56.s56.f56w)?0x10:0);
 w.controls=byte_part(w.controls,(w.record->controls));
 w.controls=byte_part(w.controls,w.controls&((int16_t)w.controls<0?0xcf:3));w.controls=byte_part(w.controls,w.controls|(w.selection));
 w.record->controls = (uint8_t)w.controls;
 return w;
}
RecordSteeringState select_record_pitch(RecordSteeringState w){
 w.controls=0;return pitch_selection(w);
}
RecordSteeringState select_record_pitch_preserving_controls(RecordSteeringState w){
 w.controls=(uint32_t)(0xffffffffu);return pitch_selection(w);
}
RecordSteeringState select_record_pitch_branch(RecordSteeringState w){
 return select_record_pitch(w);
}
