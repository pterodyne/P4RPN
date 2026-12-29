#pragma once
// Original seven-segment bitmap faces, generated once at startup.
typedef struct {
    lv_font_t font;
    lv_font_fmt_txt_dsc_t data;
    lv_font_fmt_txt_glyph_dsc_t glyphs[16];
    uint8_t bits[15*16*36/8+16];
} Face;
static Face faces[3];
static void build_face(Face *face,int size,const lv_font_t *fallback){
    static const lv_font_fmt_txt_cmap_t map={.range_start=43,.range_length=15,
        .glyph_id_start=1,.type=LV_FONT_FMT_TXT_CMAP_FORMAT0_TINY};
    static const unsigned masks[]={64,0,64,0,0,63,6,91,79,102,109,125,7,127,111};
    int offset=0,d=size/10+1,mid=size/2;
    for(int i=0;i<15;i++){
        int punct=i==1 || i==3;
        int w=punct?d+1:size/2;
        int height=size+4;
        face->glyphs[i+1]=(lv_font_fmt_txt_glyph_dsc_t){.bitmap_index=offset,
            .adv_w=(w+2)*16,.box_w=w,.box_h=height,.ofs_y=-4};
        for(int j=0;j<height;j++)for(int k=0;k<w;k++){
            int m=masks[i],on=0;
            if(punct)on=(j>=size-d && j<size) || (i==1 && j>=size && k<(height-j));
            else if(j<size){
                if(k>0 && k<w-1)on=((m&1)&&j<d)||((m&8)&&j>=size-d)||((m&64)&&j>=mid-d/2 && j<mid-d/2+d);
                if(j>1 && j<size-2 && j!=mid)on|=(k<d && (m&(j<mid?32:16))) || (k>=w-d && (m&(j<mid?2:4)));
                if(i==0 && k>=w/2-d/2 && k<w/2-d/2+d && j>size/4 && j<size*3/4)on=1;
            }
            int bit=j*w+k;
            if(on)face->bits[offset+bit/8]|=128>>(bit%8);
        }
        offset+=(w*height+7)/8;
    }
    face->data=(lv_font_fmt_txt_dsc_t){.glyph_bitmap=face->bits,.glyph_dsc=face->glyphs,.cmaps=&map,.cmap_num=1,.bpp=1};
    face->font=(lv_font_t){.get_glyph_dsc=lv_font_get_glyph_dsc_fmt_txt,.get_glyph_bitmap=lv_font_get_bitmap_fmt_txt,
        .line_height=size+4,.base_line=4,.fallback=fallback,.dsc=&face->data};
}
