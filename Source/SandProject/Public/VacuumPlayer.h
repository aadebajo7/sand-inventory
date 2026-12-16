#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
//#include "Logging/LogMacros.h"
#include "VacuumPlayer.generated.h"

class UInputComponent;
class UCameraComponent;
class USpringArmComponent;
class UInputAction;
struct FInputActionValue;

UCLASS()
class AVacuumPlayer : public ACharacter
{
	GENERATED_BODY()
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components", meta = (AllowPrivateAccess = "true"))
	UStaticMeshComponent* VacuumMesh;

	/** Third person camera */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components", meta = (AllowPrivateAccess = "true"))
	UCameraComponent* CameraComponent;
	
	/** Camera springarm */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components", meta = (AllowPrivateAccess = "true"))
	USpringArmComponent* SpringArmComponent;
	
	
protected:

	/*
	// Jump Input Action 
	UPROPERTY(EditAnywhere, Category ="Input")
	UInputAction* JumpAction;
	*/
	/** Move Input Action */
	UPROPERTY(EditAnywhere, Category ="Input")
	UInputAction* MoveAction;

	/** Look Input Action */
	UPROPERTY(EditAnywhere, Category ="Input")
	class UInputAction* LookAction;

	/** Mouse Look Input Action */
	UPROPERTY(EditAnywhere, Category ="Input")
	class UInputAction* MouseLookAction;
	
	
public:
	AVacuumPlayer();

protected:

	/** Called from Input Actions for movement input */
	void MoveInput(const FInputActionValue& Value);

	/** Called from Input Actions for looking input */
	void LookInput(const FInputActionValue& Value);

	/** Handles aim inputs from either controls or UI interfaces */
	UFUNCTION(BlueprintCallable, Category="Input")
	virtual void DoAim(float Yaw, float Pitch);

	/** Handles move inputs from either controls or UI interfaces */
	UFUNCTION(BlueprintCallable, Category="Input")
	virtual void DoMove(float Right, float Forward);
	
/*
	// Handles jump start inputs from either controls or UI interfaces
	UFUNCTION(BlueprintCallable, Category="Input")
	virtual void DoJumpStart();

	// Handles jump end inputs from either controls or UI interfaces 
	UFUNCTION(BlueprintCallable, Category="Input")
	virtual void DoJumpEnd();
*/

protected:

	/** Set up input action bindings */
	virtual void SetupPlayerInputComponent(UInputComponent* InputComponent) override;
	
	UPROPERTY(BlueprintReadOnly)
	bool is3DLocked;
	
	UPROPERTY(BlueprintReadOnly)
	FVector TargetLocation;
	
	UFUNCTION(BlueprintCallable)
	void Toggle3DLock();

public:

	/** Returns the first person mesh **/
	UStaticMeshComponent* GetFirstPersonMesh() const { return VacuumMesh; }

	/** Returns first person camera component **/
	UCameraComponent* GetFirstPersonCameraComponent() const { return CameraComponent; }
};
