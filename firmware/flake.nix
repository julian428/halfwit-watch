{
  description = "Environment for flashing.";

  inputs.nixpkgs.url = "github:NixOS/nixpkgs/nixos-unstable";

  outputs = {self, nixpkgs }:
    let
      system = "x86_64-linux";
      pkgs = nixpkgs.legacyPackages.${system};
      
      debug = pkgs.writeShellScriptBin "debug" ''
      	tio -b 115200 /dev/ttyUSB0
      '';

      analyzer = pkgs.writeShellScriptBin "analyzer" ''
      	tio -b 115200 /dev/ttyUSB0
      '';
    in
    {
      devShells.${system}.default = pkgs.mkShell {
        packages = with pkgs; [ tio debug analyzer pulseview sigrok-cli probe-rs-tools ];
      };
    };
}
