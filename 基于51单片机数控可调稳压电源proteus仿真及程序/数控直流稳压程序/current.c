#include"reg51.h"
#include"intrins.h"
#define uchar unsigned char
#define uint unsigned int
#define delay4us() {_nop_();_nop_();_nop_();_nop_();}

//定义0832引脚
sbit cs=P2^5;
sbit clk=P2^6;
sbit dio=P2^7;
//定义1602引脚 
sbit rs=P2^0;
sbit rw=P2^1;
sbit e=P2^2;

uchar display_buffer1[]="00V";
uchar display_buffer2[]="0.00A";

uchar code line1[]="Vol:";
uchar code line2[]="Cur:";

uchar key,ya=0,ya1=0,i1,j1,m,com,com1,com2;
bit flag,flag1,flag2;

void delayms(uint ms)
{
	uchar t;
	while(ms--) for(t=0;t<120;t++);
}

bit lcd_busy_check()
{
	bit result;
	rs=0;rw=1;e=1;delay4us();result=(bit)(P0&0x80);e=0;
	return result;
	
}

void lcd_write_command(uchar cmd)
{
	while(lcd_busy_check());
	rs=0;rw=0;e=0; _nop_();_nop_();P0=cmd;delay4us();
	e=1;delay4us();e=0;

}

void set_disp_pos(uchar pos)
{
	lcd_write_command(pos|0x80);
}


void lcd_write_data(uchar dat)
{
	while(lcd_busy_check());
	rs=1;rw=0;e=0;
	P0=dat;delay4us();e=0;
	e=1;delay4us();e=0;
}

void lcd_initialise()
{
	lcd_write_command(0x38);delayms(1);
	lcd_write_command(0x0c);delayms(1);
	lcd_write_command(0x06);delayms(1);
	lcd_write_command(0x01);delayms(1);
}

uchar get_ad_result()
{
	uchar i,dat1=0,dat2=0;
	cs=0;clk=0;dio=1;_nop_();_nop_();
	clk=1;_nop_();_nop_();
	clk=0;dio=1;_nop_();_nop_();
	clk=1;dio=0;_nop_();_nop_();
	clk=0;dio=0;_nop_();_nop_();
	clk=1;dio=1;_nop_();_nop_();
	clk=0;dio=1;_nop_();_nop_();
	for(i=0;i<8;i++)
	{
		clk=1; _nop_();_nop_();
		clk=0; _nop_();_nop_();
		dat1=dat1<<1|dio;
	}
	for(i=0;i<8;i++)
	{
		dat2=dat2|((uchar)(dio)<<i);
		clk=1;_nop_();_nop_();
		clk=0;_nop_();_nop_();
	}
	cs=1;
	return(dat1==dat2)?dat1:0;

}

//
void key_scan()
{
//	uchar com,com1,com2,flag,flag2;
	com1=0x00;
	com2=0x00;
	delayms(40);//delay();
	P1=0xf0;
	if(P1!=0xf0)
	{
		com1=P1;
		P1=0x0f;
		com2=P1;  
	}
	P1=0xf0;
	while(P1!=0xf0);
	com=com1|com2;
	if(com==0xee)m=0;
	if(com==0xed)m=1;
	if(com==0xeb)m=2;
	if(com==0xe7)m=3;
	if(com==0xde)m=4;
	if(com==0xdd)m=5;
	if(com==0xdb)m=6;
	if(com==0xd7)m=7;
	if(com==0xbe)m=8;
	if(com==0xbd)m=9;
	if(com==0xbb)flag=1;	    //确定
	if(com==0xb7)flag2=1;		//取消	
	j1=j1+1;
	if(j1==1) i1=m;
	if(j1==2 && flag==0) i1=i1*10+m;
   	if(flag==1)
	{
		j1=0;
		key=i1;
		i1=0;
		m=0;
		flag=0;
		flag1=1;
	}
	if(flag2==1)
	{
		key=0;i1=0;flag2=0;j1=0;//	flag1=0;
	}	 
	if(j1>=3) {i1=0;flag=0;j1=0;}
}

void main()
{
 	uchar k,d1,d2,d3;
	uint d;
	P3=0x00;
	P2=0x00;
	P0=0x00;
	lcd_initialise();
	delayms(10);
	while(1)
	{
	 	P1=0xf0;
		if(P1!=0xf0)
		{
			key_scan();
			if(key>=0 && key<=30 && flag1==1)   //等确定后再更新数据
			{
			 	flag1=0;
				ya=key;
				ya1=key*8;
				if(ya >= 30 || ya1 >= 240)
				{
					ya=30;ya1=240;
				}
				P3=ya1;
				display_buffer1[0]=ya/10+'0';
				display_buffer1[1]=ya%10+'0';
			
			}
		}
		set_disp_pos(0x00);	   //显示电压第一行

		k=0;				   //显示Vol:
		while(line1[k]!='\0')
		lcd_write_data(line1[k++]);
		
		k=0;					//显示电压值
		while(display_buffer1[k]!='\0')
		lcd_write_data(display_buffer1[k++]);
			   
		d=get_ad_result()*500.0/510;
		d1=d/100;
		d2=d/10%10;
		d3=d%10;
		if(d3<=6 &&d2==0)
		{
			d3=d3-3;
		}

		else if(d3<=10 && d2==0)
		{
			d3=d3-2;
		}
		else if(d2>0)
		{
		   d=d-1;
		   d2=d/10%10;
		   d3=d%10;
		}	 
		display_buffer2[0]=d1+'0';
		display_buffer2[2]=d2+'0';
		display_buffer2[3]=d3+'0';

				
		set_disp_pos(0x40);	   //显示电流第二行

		k=0;				   //显示Cur:
		while(line2[k]!='\0')
		lcd_write_data(line2[k++]);

		k=0;				   //显示电流值
		while(display_buffer2[k]!='\0')
		lcd_write_data(display_buffer2[k++]);/**/	
	}
}