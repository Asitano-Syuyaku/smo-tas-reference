package com.vectorcalculator;

import java.util.Locale;

// tt_h24_cliff, F275. XZ speed cap 24. Stick angles in the TSV are absolute.
public class TreeTJ {
    static final double X = 2352.929443, Y = 1464.391602, Z = 8027.421875;
    static final double AXIS = Math.atan2(-23.845116, -5.799475) + 2*Math.PI;
    // 引数: TJのF数 [着地X 着地Z 終わりのFacing]
    static double LAND_X = 200, LAND_Z = 7150, FACE = 247;
    static Movement TJ;
    static double[] sticks(int n, double split) {
        double[] result = new double[n];
        result[0] = AXIS - Math.toRadians(245);
        for (int i=1; i<n; ++i) {
            // Front-load lateral acceleration and finish facing the cliff.
            result[i] = i>=n-10 ? AXIS-Math.toRadians(FACE)
                : Math.toRadians(89.8 * Math.clamp(split-i+1,0,1));
        }
        return result;
    }
    static double[][] simulate(double[] a) {
        ComplexVector vector = new ComplexVector(TJ, AXIS, a, true);
        vector.calcDisp();
        return vector.calcFrameByFrame();
    }
    public static void main(String[] args) {
        Locale.setDefault(Locale.ROOT);
        if(args.length>3){LAND_X=Double.parseDouble(args[1]);LAND_Z=Double.parseDouble(args[2]);FACE=Double.parseDouble(args[3]);}
        Properties.getInstance();
        TJ = new Movement("Triple Jump", 24., 10);
        for (int n=28; n<=54; ++n) {
            double low=0, high=n-11;
            for (int i=0; i<32; ++i) {
                double mid=(low+high)/2;
                double[] a=simulate(sticks(n,mid))[n-1];
                double cross=a[3]*(LAND_Z-Z-a[2])-a[5]*(LAND_X-X-a[0]);
                if(cross>0) low=mid; else high=mid;
            }
            double[] s=sticks(n,low);
            double[][] rows=simulate(s);
            double[] a=rows[n-1];
            System.err.printf("%dF split %.3f end %.2f %.2f %.2f h %.3f gap %.2f yaw %.3f%n",
                n,low,X+a[0],Y+a[1],Z+a[2],a[6],Math.hypot(LAND_X-X-a[0],LAND_Z-Z-a[2]),
                Math.toDegrees(Math.atan2(a[3],a[5]))+360);
            if(n!=Integer.parseInt(args[0]))continue;
            System.out.println("f,ls,x,y,z,vx,vy,vz,h");
            for(int i=0;i<n;i++){
                a=rows[i];
                System.out.printf("%d,%.7f,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f%n",276+i,
                    Math.toDegrees(AXIS-s[i])-90,X+a[0],Y+a[1],Z+a[2],a[3],a[4],a[5],a[6]);
            }
        }
    }
}
