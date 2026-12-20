package com.vectorcalculator;
import java.util.*;
public class Sweep {
 public static void main(String[] args) {
  Properties.getInstance();
  int n=Integer.parseInt(args[0]),step=Integer.parseInt(args[1]);
  double[] angles=new double[n];
  ComplexVector v=new ComplexVector(new Movement("Triple Jump",24.,8),0.,angles,true);
  double[] best=new double[8001]; String[] row=new String[8001];
  long total=0;
  for(int i=-180;i<=180;i+=step)for(int j=-180;j<=180;j+=step)for(int k=1;k<n;k++){
   Arrays.fill(angles,0,k,Math.toRadians(i*.5));Arrays.fill(angles,k,n,Math.toRadians(j*.5));
   v.calcDisp(); total++;
   int b=(int)Math.round(v.dispSideways*10)+4000;
   double speed=Math.hypot(v.finalForwardVelocity,v.finalSidewaysVelocity);
   if(speed>best[b]){best[b]=speed; row[b]=n+","+i*.5+","+j*.5+","+k+","+v.dispForward+","+v.dispSideways+","+speed;}
  }
  System.err.println(total+" "+v.calcDispY());
  for(String s:row)if(s!=null)System.out.println(s);
 }
}
