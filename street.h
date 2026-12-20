#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <queue>
#include <vector>

// Incremental A* over a local grid. Each cell must snap to a nearby road node.
template<class Point> struct StreetSearch {
 static constexpr int side=71,mid=side/2,center=mid*side+mid;
 static constexpr float step=10;
 struct Cell {Point point{};float cost=1e9f;int parent=-1;bool tested=false,valid=false,closed=false;};
 struct Entry {float score;int id;bool operator<(const Entry& b)const{return score>b.score;}};
 std::array<Cell,side*side> cells{};
 std::priority_queue<Entry> open;
 Point origin{},end{};
 bool running=false;
 int expanded=0;
 std::vector<Point> path;
 static float dist(Point a,Point b){return std::hypot(a.x-b.x,a.y-b.y,a.z-b.z);}
 void start(Point a,Point b){
    origin=a;end=b;cells.fill(Cell{});open={};expanded=0;path.clear();
    cells[center]={a,0,-1,true,true,false};open.push({0,center});running=true;
 }
 template<class Snap> void advance(Snap snap,int budget=6){
    while(running&&budget-->0){
       if(open.empty()||expanded>=650){running=false;return;}
       int id=open.top().id;open.pop();
       auto& u=cells[id];if(u.closed)continue;
       u.closed=true;++expanded;
       if(dist(u.point,end)<15){
          for(int j=id;j!=center;j=cells[j].parent)path.push_back(cells[j].point);
          std::reverse(path.begin(),path.end());running=false;return;
       }
       for(int dx=-1;dx<=1;dx++)for(int dy=-1;dy<=1;dy++){
          int x=id%side+dx,y=id/side+dy;
          if(x<0||y<0||x>=side||y>=side)continue;
          int k=y*side+x;auto& v=cells[k];if(v.closed)continue;
          if(!v.tested){
             Point q{origin.x+(x-mid)*step,origin.y+(y-mid)*step,u.point.z};
             v.tested=true;v.valid=snap(q,v.point)&&dist(q,v.point)<10;
          }
          if(!v.valid)continue;
          float edge=dist(u.point,v.point);
          if(edge>18||std::abs(u.point.z-v.point.z)>5||u.cost+edge>=v.cost)continue;
          v.parent=id;v.cost=u.cost+edge;
          open.push({v.cost+dist(v.point,end),k});
       }
    }
 }
};
template<class Point> Point routeSegment(Point here,Point dest,float reach){
 float d=StreetSearch<Point>::dist(here,dest);
 if(d<=reach)return dest;
 float f=reach/d;
 return Point{here.x+(dest.x-here.x)*f,here.y+(dest.y-here.y)*f,here.z+(dest.z-here.z)*f};
}
