#pragma once
// Shared accepted pause/main-menu contour. Darkness is never an alpha key:
// retain the complete interior, including asymmetric black rail/banner shadows.
namespace MenuFrameMask {
inline std::vector<uint8_t> coverage(const std::vector<uint8_t>& background,const std::vector<uint8_t>& palette,bool completeMenuFooter=false){
 if(background.size()!=640*480||palette.size()!=768)throw std::runtime_error("Invalid original menu frame mask inputs");
 std::array<int,480> left,right,footerLeft,footerRight;left.fill(640);right.fill(-1);footerLeft.fill(640);footerRight.fill(-1);
 for(int y=0;y<480;y++)for(int x=0;x<640;x++){const int k=background[size_t(y)*640+x]*3;const int r=palette[k],g=palette[k+1],b=palette[k+2];if(std::max({r,g,b})>32){left[y]=std::min(left[y],x);right[y]=std::max(right[y],x);}if(y>=417&&r>32&&r>g*2&&r>b*2){footerLeft[y]=std::min(footerLeft[y],x);footerRight[y]=std::max(footerRight[y],x);}}
 // The paired rails establish the silhouette; right-side lighting is darker.
 // These accepted extents retain that dark side, rather than cutting by color.
 for(int y=40;y<418;y++)right[y]=std::max(right[y],631);
 for(int y=418;y<=448;y++){int railEdge=-1;for(int x=580;x<640;x++){const int k=background[size_t(y)*640+x]*3;if(palette[k+1]>palette[k]&&palette[k+2]>palette[k]&&std::max(palette[k+1],palette[k+2])>32)railEdge=x;}if(railEdge>=0)right[y]=std::max(right[y],std::min(639,railEdge+3));}
 std::vector<uint8_t> mask(640*480);for(int y=0;y<480;y++)for(int x=0;x<640;x++){const bool body=x>=left[y]&&x<=right[y],shadow=y>=3&&x>=footerLeft[y-3]+2&&x<=footerRight[y-3]+2;mask[size_t(y)*640+x]=body||shadow;}
 // The original footer's last dark left steps fall outside its red threshold.
 // Match the opposite end's silhouette only; preserve the original RGB shades.
 if(completeMenuFooter)for(int y=466;y<=469;y++){int last=-1,first=640;for(int x=0;x<640;x++)if(mask[size_t(y)*640+x]){first=std::min(first,x);last=x;}if(last>=0)for(int x=639-last;x<first;x++)mask[size_t(y)*640+x]=1;}
 mask[435*640+10]=0;return mask;
}
}
