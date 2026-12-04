module rc_pwm_in (
    input wire clk,
    input wire reset_n,
    input wire [3:0] pwm_in,
    input wire [2:0] address,
    input wire read,
    output reg [31:0] readdata
);
endmodule