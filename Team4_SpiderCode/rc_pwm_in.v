
module rc_pwm_in (
    input wire clk,
    input wire reset_n,
    input wire [3:0] pwm_in,
    input wire [2:0] address,
    input wire read,
    output reg [31:0] readdata
);

    reg [3:0] sync1;
    reg [3:0] sync2;
    reg [3:0] previous;
    reg [3:0] valid;

    reg [31:0] counter [0:3];
    reg [31:0] pulse_width [0:3];
    reg [31:0] timeout_count [0:3];

    integer i;

    always @(posedge clk or negedge reset_n)
    begin
        if (!reset_n)
        begin
            sync1 <= 0;
            sync2 <= 0;
            previous <= 0;
            valid <= 0;

            for (i = 0; i < 4; i = i + 1)
            begin
                counter[i] <= 0;
                pulse_width[i] <= 0;
                timeout_count[i] <= 5000000;
            end
        end

        else
        begin
            sync1 <= pwm_in;
            sync2 <= sync1;
            previous <= sync2;

            for (i = 0; i < 4; i = i + 1)
            begin
                if (timeout_count[i] < 5000000)
                    timeout_count[i] <=
                        timeout_count[i] + 1;
                else
                    valid[i] <= 0;

                if (sync2[i] && !previous[i])
                    counter[i] <= 1;

                else if (sync2[i])
                begin
                    if (counter[i] < 110001)
                        counter[i] <= counter[i] + 1;
                end

                else if (!sync2[i] && previous[i])
                begin
                    pulse_width[i] <= counter[i];
                    counter[i] <= 0;

                    if (counter[i] >= 40000 &&
                        counter[i] <= 110000)
                    begin
                        valid[i] <= 1;
                        timeout_count[i] <= 0;
                    end
                    else
                        valid[i] <= 0;
                end
            end
        end
    end

    always @(*)
    begin
        case (address)
            3'd0: readdata = pulse_width[0];
            3'd1: readdata = pulse_width[1];
            3'd2: readdata = pulse_width[2];
            3'd3: readdata = pulse_width[3];
            3'd4: readdata = {28'b0, valid};
            default: readdata = 32'b0;
        endcase
    end

endmodule
