// Copyright (c) 2026 Emilia Kozioł. All rights reserved
//
// Bus arbiter module written in Verilog for ATF1508ASV
//
// Features a non-preemptive, one-hot, round-robin bus arbiter for 4 RISC-V agents
// sharing a single SPI bus (multi master).
//
// The state is self-healing and holds the grant until the active agent
// deasserts request, then cycles the token to the next requester (1 -> 2 -> 3 -> 4 -> 1...).

module arbiter (
    input clk,
    input [3:0] request,
    output reg [3:0] grant
);
    reg [3:0] token      = 4'b0001;
    reg [3:0] next_token = 4'b0010;
    
    wire is_token_valid = (token == 4'b0001) || (token == 4'b0010) || 
                          (token == 4'b0100) || (token == 4'b1000);
    
    wire [3:0] rot1 = {token[2:0], token[3]};
    wire [3:0] rot2 = {token[1:0], token[3:2]};
    wire [3:0] rot3 = {token[0],   token[3:1]};
    
    always @(*) begin
        if (|(token & request))
            next_token = token;
        else if (|(rot1 & request))
            next_token = rot1;
        else if (|(rot2 & request))
            next_token = rot2;
        else if (|(rot3 & request))
            next_token = rot3;
        else
            next_token = token;
    end
    
    always @(posedge clk) begin
        if (!is_token_valid) begin
            token <= 4'b0001;
            grant <= 4'b0000;
        end else begin
            token <= next_token;
            grant <= next_token & request;
        end
    end

endmodule
